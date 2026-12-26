/*
 *
 * COMPUTER ARCHITECTURE PROJECT
 * Main.cpp - Multi-threaded program
 * 
 * 
 * This work was completed (only) by a sophomore student
 * Akimov Arsenii
 * 
 * The filter that was implemented is Sepia
 * The data type used for array operations is Float
 * 
 * 
 * Created: December 8, 2026
 */

#include <stdio.h>
#include <math.h>
#include <pthread.h>
#include <CImg.h>
#include <time.h>

const int REPETITIONS = 40;
const unsigned short NUM_THREADS = 8;
// I have 1 CPU with 8 cores with 2 threads on each, but 8 logical threads are allocated to VM

using namespace cimg_library;

// Data type for image components
typedef float data_t;

// Image being processed and output image file name
const char* SOURCE_IMG      = "bailarina.bmp";
const char* DESTINATION_IMG = "bailarina3.bmp"; // For filter 1 I've used 2 instead of 3 in the destination image name

// Initialization of time variables
struct timespec tStart, tEnd;
double dElapsedTimeS;

// Filter argument data type
typedef struct {
	// Pointers to the R, G and B components of initial image
	data_t *pRsrc;
	data_t *pGsrc;
	data_t *pBsrc;

	// Pointers to the R, G and B components of destination image
	data_t *pRdst;
	data_t *pGdst;
	data_t *pBdst;
	uint pixelCount; // Size of the image in pixels
	uint thrNum; // Number of current thread
} filter_args_t;


/***********************************************
 * 
 * Algorithm. Image filter.
 * 
 * *********************************************/

 
// // FILTER 1
// // Now we are working with threads and pthread allows us to use
// // ONLY void* function that returns NULL, so we'll change it a little
// // Input should be also of type void*
// void *filter (void *arg)
// {
// 	// Sepia - Microsoft / GDI+
//
// 	filter_args_t *args = (filter_args_t *) arg;
// 	// From now on, we will replace all instances of "args." with "args->"
//
// 	int T = -20;
// 	float C = ((100.0f+T)/100.0f) * ((100.0f+T)/100.0f);
//
// 	// Here pixels divided in blocks of 8, i.e. thread 0 operates only pixels 0, 8, 16, thread 1 operates only pixels 1, 9, 17, etc.
// 	// But it can be not effective since cache is divided in lines of 64 bytes (1 float = 4 byte)
// 	// Because all threads write to the same cache lines (indixes k and k+8 per 16 floats),
//  // the cores suffer from false sharing
// 	for (uint i = args->thrNum; i < args->pixelCount; i = i + NUM_THREADS)
// 	{
//
// 		float newR = (0.393f*(*(args->pRsrc + i)) + 0.769f*(*(args->pGsrc + i)) + 0.189f*(*(args->pBsrc + i)))*C;
// 		float newG = (0.349f*(*(args->pRsrc + i)) + 0.686f*(*(args->pGsrc + i)) + 0.168f*(*(args->pBsrc + i)))*C;
// 		float newB = (0.272f*(*(args->pRsrc + i)) + 0.534f*(*(args->pGsrc + i)) + 0.131f*(*(args->pBsrc + i)))*C;
//
// 		if (newR > 255)
// 			*(args->pRdst + i) = 255;
// 		else
// 			*(args->pRdst + i) = newR;
//
// 		if (newG > 255)
// 			*(args->pGdst + i) = 255;
// 		else
// 			*(args->pGdst + i) = newG;
//
// 		if (newB > 255)
// 			*(args->pBdst + i) = 255;
// 		else
// 			*(args->pBdst + i) = newB;
// 	}
//
// 	return NULL; // Mandatory for functions of type void*
// }


// FILTER 2
// Now we are working with threads and pthread allows us to use
// ONLY void* function that returns NULL, so we'll change it a little
// Input should be also of type void*
void *filter (void *arg)
{
	// Sepia - Microsoft / GDI+

	filter_args_t *args = (filter_args_t *) arg;
	// From now on, we will replace all instances of "args." with "args->" 

	// Define variables to store information about the start 
	// and end of the block that sequentially stores pixels
	// For each thread block is unique
	uint blockStart = args->thrNum * (args->pixelCount / NUM_THREADS);
	uint blockEnd;

	// Handle special case when last thread should operate all pixels up to last one
	if(args->thrNum == NUM_THREADS-1)
	{
		blockEnd = args->pixelCount;
	} else {
		blockEnd = (args->thrNum + 1) * (args->pixelCount / NUM_THREADS);
	}

	// Step 1: Applying contrast
	// Since the value of T is NOT mentioned either in the lab report or
	// in the PDF file describing the algorithm, I will assume that T equals -20
	int T = -20;
	float C = ((100.0f+T)/100.0f) * ((100.0f+T)/100.0f);

	// Here we divide our image in NUM_THREADS blocks, so each thread works with its own data area
	// and each thread writes only to its own adjacent range, so threads share cache lines only at block borders
	// This division in blocks correctly operates cases with odd number of threads as well (I've checked for 7 threads)
	for (uint i = blockStart; i < blockEnd; i++)
	{

		float newR = (0.393f*(*(args->pRsrc + i)) + 0.769f*(*(args->pGsrc + i)) + 0.189f*(*(args->pBsrc + i)))*C;
		float newG = (0.349f*(*(args->pRsrc + i)) + 0.686f*(*(args->pGsrc + i)) + 0.168f*(*(args->pBsrc + i)))*C;
		float newB = (0.272f*(*(args->pRsrc + i)) + 0.534f*(*(args->pGsrc + i)) + 0.131f*(*(args->pBsrc + i)))*C;

		// Handler for cases where colour values exceed 255
		if (newR > 255)
			*(args->pRdst + i) = 255;
		else
			*(args->pRdst + i) = newR;

		if (newG > 255)
			*(args->pGdst + i) = 255;
		else
			*(args->pGdst + i) = newG;

		if (newB > 255)
			*(args->pBdst + i) = 255;
		else
			*(args->pBdst + i) = newB;
	}

	return NULL; // Mandatory for functions of type void*
}

int main() {
	// Opens input image and initialize it
	CImg<data_t> srcImage(SOURCE_IMG);

	filter_args_t filter_args;
	data_t *pDstImage;

	/***************************************************
	 *   Variables initialization.
	 *   - Prepare variables for the algorithm
	 *   - This is not included in the benchmark time
	 */

	srcImage.display(); // Displays the SOURCE image
	//* In order to let the program continue work, we should close openned tab

	uint width = srcImage.width();
	uint height = srcImage.height();
	uint nComp = srcImage.spectrum();

	// Calculating image size in pixels
	filter_args.pixelCount = width * height; // Store this value in our predefined structure

	// Allocate memory space for destination image components
	pDstImage = (data_t *) malloc (filter_args.pixelCount * nComp * sizeof(data_t));
	if (pDstImage == NULL)
	{
		perror("Allocating destination image");
		exit(-2);
	}

	// Pointers to the componet arrays of the source image
	filter_args.pRsrc = srcImage.data(); // srcImage stored as CImg structure, so we need to access its data
	filter_args.pGsrc = filter_args.pRsrc + filter_args.pixelCount;
	filter_args.pBsrc = filter_args.pGsrc + filter_args.pixelCount;

	// Pointers to the RGB arrays of the destination image
	filter_args.pRdst = pDstImage; // pDstImage is a pointer to the array of pixels that we have created
	filter_args.pGdst = filter_args.pRdst + filter_args.pixelCount;
	filter_args.pBdst = filter_args.pGdst + filter_args.pixelCount;

	/***********************************************
	 *   Algorithm start.
	 *   - Measure initial time
	 */

	if (clock_gettime(CLOCK_MONOTONIC, &tStart) != 0)
	{
		perror("clock_gettime");
		exit(EXIT_FAILURE);
	}

	/************************************************
	 * Algorithm.
	 */

	for(int i = 1; i<= REPETITIONS; i++)
	{

		// Array of all threads
		pthread_t Threads[NUM_THREADS];
		filter_args_t filter_args_thread[NUM_THREADS];

		// Create threads
		for (uint i = 0; i < NUM_THREADS; i++)
		{
			// We create a special argument storage area that is passed to each thread
			filter_args_thread[i] = filter_args;
			// And for each of that storages we identify thread number
			filter_args_thread[i].thrNum = i;

			int pthread_ret = pthread_create(
				&Threads[i], NULL, filter, &filter_args_thread[i]
			);

			if (pthread_ret != 0)
			{
				fprintf(stderr,
					"ERROR: pthread_create error code: %d.\n",
					pthread_ret);
				exit(EXIT_FAILURE);
			}
		}

		// Wait for all threads
		for (int  i = 0; i < NUM_THREADS; i++)
		{
			int pthread_ret = pthread_join(Threads[i], NULL);

			if (pthread_ret != 0)
			{
				fprintf(stderr,
						"ERROR: pthread_join error code: %d.\n",
						pthread_ret);
				exit(EXIT_FAILURE);
			}
		}

	}

	/***********************************************
	 *   End of the algorithm.
	 *   - Measure the end time
	 *   - Calculate the elapsed time
	 */

	if (clock_gettime(CLOCK_MONOTONIC, &tEnd) != 0)
	{
		perror("clock_gettime");
		exit(EXIT_FAILURE);
	}

	printf("Finished successfully!\n");
	dElapsedTimeS = (double)(tEnd.tv_sec - tStart.tv_sec);
	dElapsedTimeS += (double)(tEnd.tv_nsec - tStart.tv_nsec) / 1e+9;

	// Show the elapsed time
	printf("Elapsed time	: %.9f s. \n", dElapsedTimeS);

	// Creating a new image object with filter applied
	CImg<data_t> dstImage(pDstImage, width, height, 1, nComp);

	// Store destination image in disk with provided name
	dstImage.save(DESTINATION_IMG);

	// Display OUTPUT image
	dstImage.display();
	//* In order to program to stop, we have to close just openned tab

	// Free memory, because we store the same image twice!
	free(pDstImage);

	return 0;
}