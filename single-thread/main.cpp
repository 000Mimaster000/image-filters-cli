/*
 *
 * COMPUTER ARCHITECTURE PROJECT
 * Main.cpp - Single-threaded program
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
#include <time.h>
#include <CImg.h> // external library that helps us process images and work with them


// This number of iterations was determined experimentally so that 
// the reference version of the program would run in 8 to 15 seconds
const int REPETITIONS = 40; 

using namespace cimg_library; // allows us to adress CImg classes without writing cimg_library

// Data type for image components
typedef float data_t; // a new name that can be used interchangeably with "float"

//! The image must be in the same folder FROM WHICH the program is run.
// If the program is run from the source code folder, the image must be in that same folder.
const char* SOURCE_IMG      = "bailarina.bmp";
const char* DESTINATION_IMG = "bailarina2.bmp";

// Defining variables for calculating time elapsed
struct timespec tStart, tEnd;
double dElapsedTimeS;

// Filter argument data type
// Convinient way of storing pixel related information in one single structure
typedef struct {
	// Pointers to the R, G and B components of inital image
	data_t *pRsrc;
	data_t *pGsrc;
	data_t *pBsrc;

	// Pointers to the R, G and B components of destination image
	data_t *pRdst;
	data_t *pGdst;
	data_t *pBdst;
	uint pixelCount; // Size of the image in pixels
} filter_args_t;


/***********************************************
 * 
 * Algorithm. Image filter.
 * 
 * *********************************************/


void filter (filter_args_t args) {
	// Sepia 1 - Microsoft / GDI+


	// Step 1: Applying contrast
	// Since the value of T is NOT mentioned either in the lab report or
	// in the PDF file describing the algorithm, I will assume that T equals -20
	int T = -20;
	float C = ((100.0f+T)/100.0f) * ((100.0f+T)/100.0f);

	for (uint i = 0; i < args.pixelCount; i++)
	{
		// Step 2: Applying sepia
		float newR = (0.393f*(*(args.pRsrc + i)) + 0.769f*(*(args.pGsrc + i)) + 0.189f*(*(args.pBsrc + i)))*C;
		float newG = (0.349f*(*(args.pRsrc + i)) + 0.686f*(*(args.pGsrc + i)) + 0.168f*(*(args.pBsrc + i)))*C;
		float newB = (0.272f*(*(args.pRsrc + i)) + 0.534f*(*(args.pGsrc + i)) + 0.131f*(*(args.pBsrc + i)))*C;

		// Handler for cases where colour values exceed 255
		if (newR > 255)
			*(args.pRdst + i) = 255;
		else
			*(args.pRdst + i) = newR;

		if (newG > 255)
			*(args.pGdst + i) = 255;
		else
			*(args.pGdst + i) = newG;

		if (newB > 255)
			*(args.pBdst + i) = 255;
		else
			*(args.pBdst + i) = newB;
	}
}

int main() {
	// Open file and object initialization
	CImg<data_t> srcImage(SOURCE_IMG); // converts Image into array of consecutively stored Red, Green and Blue pixels

	// here <data_t> means that all the image data (colour components) will be of data_t type (i.e. float)
	// equivalent notation: CImg<float> ...
	// CImg is a class of the external library with its own fields:
	//* CImg<T>(const T *const values, 
    //*     const unsigned int size_x, // width
    //*     const unsigned int size_y, // height
    //*     const unsigned int size_z, // depth / number of layers
    //*     const unsigned int size_c, // spectrum (number of colour channels)
    //*     const bool is_shared = false)
	// srcImage is OUR name for the created object, where we load the data of SOURCE_IMG, i.e. bailarina.bmp


	filter_args_t filter_args;
	data_t *pDstImage; // Pointer to the new image pixels


	/***************************************************
	 *   Variables initialization.
	 *   - Prepare variables for the algorithm
	 *   - This is NOT included in the benchmark time
	 */

	srcImage.display(); // Displays the source image
	uint width = srcImage.width();// Getting information from the source image
	uint height = srcImage.height();	
	uint nComp = srcImage.spectrum();// source image number of components
	         // Common values for spectrum (number of image components):
				//  B&W images = 1
				//	Normal color images = 3 (RGB)
				//  Special color images = 4 (RGB and alpha/transparency channel)

	//* width(), height(), spectrum() are all methods of CImg

	// Calculating image size in pixels
	filter_args.pixelCount = width * height;
	
	// Allocate memory space for destination image components
	pDstImage = (data_t *) malloc (filter_args.pixelCount * nComp * sizeof(data_t)); // actual memory needed for raw image
	if (pDstImage == NULL) {
		perror("Allocating destination image");
		exit(-2);
	}

	// Pointers to the componet arrays of the source image

	// We have an array where all R,G and B components are stored consecutively
	// Firstly we have pixelCount Red components, than pixelCount Green components and then pixelCount Blue components
	// first red component is related to the first green component and both of them are related to the
	// first blue component. Three of them correspond to the first pixel of the image. Then each
	// second colour component correspond to the second pixel and so on...

	filter_args.pRsrc = srcImage.data(); // pRcomp points to the R component array
	filter_args.pGsrc = filter_args.pRsrc + filter_args.pixelCount; // pGcomp points to the G component array
	filter_args.pBsrc = filter_args.pGsrc + filter_args.pixelCount; // pBcomp points to B component array
	
	// Pointers to the RGB arrays of the destination image
	// orginized the same as pointers to the source components!
	filter_args.pRdst = pDstImage; // beginning of the array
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

	// In my case, ~40 times is needed for algorithm to execute from 8 to 15 seconds
	for (int i = 1; i <= REPETITIONS; i++)
	{
		filter(filter_args);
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
    printf("Elapsed time    : %.9f s.\n", dElapsedTimeS);

		
	// Create a new image object with the calculated pixels
	// In case of normal color images use nComp=3,
	// In case of B/W images use nComp=1.

	/*
	* pDstImage - pointer to the beginning of the prepared data
	* width - the same as of source image
	* height - the same as of source image
	* 1 - depth of the Image (for 3D images like for tomography)
	* nComp - colour component (how many different), usually 1,3 or 4
	*/
	CImg<data_t> dstImage(pDstImage, width, height, 1, nComp);

	// Store destination image in disk
	dstImage.save(DESTINATION_IMG); 

	// Display destination image
	dstImage.display();
	
	// Free memory
	free(pDstImage);

	return 0;
}
