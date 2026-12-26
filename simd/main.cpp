/*
 *
 * COMPUTER ARCHITECTURE PROJECT
 * Main.cpp - SIMD program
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
#include <CImg.h> // external library that converts BMP to an array
#include <immintrin.h>

const int REPETITIONS = 40;
const int ITEMS_PER_PACKET = (sizeof(__m256)/sizeof(float)); //8

using namespace cimg_library; // allows us to adress CImg classes without writing cimg_library

// Data type for image components
typedef float data_t; // different name for float

//! The image must be in the same folder FROM WHICH the program is run.
// If the program is run from the source code folder, the image must be in that same folder.
const char* SOURCE_IMG      = "bailarina.bmp";
const char* DESTINATION_IMG = "bailarina2.bmp";

// Defining variables for calculating time elapsed
struct timespec tStart, tEnd;
double dElapsedTimeS;

// Filter argument data type
// Convinient way of storing pixel related info in one structure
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
	// The number of complete packets into which an array of pixels can be split. 
	// Each packet contains ITEMS_PER_PACKET items.
    uint nPackets;
} filter_args_t;


/***********************************************
 * 
 * Algorithm. Image filter.
 * 
 * *********************************************/


void filter (filter_args_t args) {

	// Sepia 1 - Microsoft / GDI+

	// Since the value of T is NOT mentioned either in the lab report or
	// in the PDF file describing the algorithm, I will assume that T equals -20
	int T = -20;
	float C_val = ((100.0f+T)/100.0f) * ((100.0f+T)/100.0f);

	/*
	Since my processor's ISA supports AVX/AVX2 but DOES NOT support AVX-512F, 
	the maximum size of the extended register used to perform SIMD operations 
	is limited to 256 bits (32 bytes). Since the data type I’ve chosen is float, 
	which is represented by 32 bits (4 bytes), a single special register can hold 8 
	float variables, and we’ll operate on all of them at once. 
	
	Since I’m using float variables, I must use the "ps" suffix for each operation, 
	which is intended for working with single-precision float (as opposed to double-precision).
	As a result, operations in the special register will take the form _mm256_OPERATION_ps

	As for special data types, I will use __m256 for the reasons mentioned above
	*/
	__m256 C = _mm256_set1_ps(C_val);


    __m256 cRR = _mm256_set1_ps(0.393f);
    __m256 cRG = _mm256_set1_ps(0.769f);
    __m256 cRB = _mm256_set1_ps(0.189f);
        
    __m256 cGR = _mm256_set1_ps(0.349f);
    __m256 cGG = _mm256_set1_ps(0.686f);
    __m256 cGB = _mm256_set1_ps(0.168f);

    __m256 cBR = _mm256_set1_ps(0.272f);
    __m256 cBG = _mm256_set1_ps(0.534f);
    __m256 cBB = _mm256_set1_ps(0.131f);

    __m256 V255 = _mm256_set1_ps(255.0f);

	for (uint i = 0; i < args.nPackets; i++)
	{
		// Load the R, G, and B component values into the appropriate variables
        __m256 r = _mm256_loadu_ps((args.pRsrc + i*ITEMS_PER_PACKET));
        __m256 g = _mm256_loadu_ps((args.pGsrc + i*ITEMS_PER_PACKET));
        __m256 b = _mm256_loadu_ps((args.pBsrc + i*ITEMS_PER_PACKET));

		// Step 1: Applying contrast
		// Step 2: Applying sepia
        __m256 newR = _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(cRR,r),_mm256_mul_ps(cRG,g)),_mm256_mul_ps(cRB,b));
        __m256 newG = _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(cGR,r),_mm256_mul_ps(cGG,g)),_mm256_mul_ps(cGB,b));
        __m256 newB = _mm256_add_ps(_mm256_add_ps(_mm256_mul_ps(cBR,r),_mm256_mul_ps(cBG,g)),_mm256_mul_ps(cBB,b));

		/*
		It was easier for me to do this after applying sepia so that the formula 
		wouldn't be too cumbersome. Contrast is applied after sepia, in the same order 
		as in the scalar versions, so results are identical in every bit;
		*/
		newR = _mm256_mul_ps(newR,C);
        newG = _mm256_mul_ps(newG,C);
        newB = _mm256_mul_ps(newB,C);

        // Preventing from component value to overflow (instead of if sentences)
        newR = _mm256_min_ps(newR,V255);
        newG = _mm256_min_ps(newG,V255);
        newB = _mm256_min_ps(newB,V255);

		// Store calculated values
        _mm256_storeu_ps((args.pRdst + i*ITEMS_PER_PACKET), newR);
        _mm256_storeu_ps((args.pGdst + i*ITEMS_PER_PACKET), newG);
        _mm256_storeu_ps((args.pBdst + i*ITEMS_PER_PACKET), newB);
	}

	// Handler for cases where the last packet cannot be filled completely
    int dataInExcess = (args.pixelCount)%(sizeof(__m256)/sizeof(float));

    for (int i = 0; i < dataInExcess; i++){
        *(args.pRdst + args.nPackets * ITEMS_PER_PACKET + i) = (*(args.pRsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.393f + *(args.pGsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.769f + *(args.pBsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.189f)*C_val;
        *(args.pGdst + args.nPackets * ITEMS_PER_PACKET + i) = (*(args.pRsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.349f + *(args.pGsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.686f + *(args.pBsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.168f)*C_val;
        *(args.pBdst + args.nPackets * ITEMS_PER_PACKET + i) = (*(args.pRsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.272f + *(args.pGsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.534f + *(args.pBsrc + args.nPackets * ITEMS_PER_PACKET + i)*0.131f)*C_val;
        
		// Preventing from component value to overflow
        if(*(args.pRdst + args.nPackets * ITEMS_PER_PACKET + i) > 255) {
            *(args.pRdst + args.nPackets * ITEMS_PER_PACKET + i) = 255;
        }

        if(*(args.pGdst + args.nPackets * ITEMS_PER_PACKET + i) > 255) {
            *(args.pGdst + args.nPackets * ITEMS_PER_PACKET + i) = 255;
        }

        if(*(args.pBdst + args.nPackets * ITEMS_PER_PACKET + i) > 255) {
            *(args.pBdst + args.nPackets * ITEMS_PER_PACKET + i) = 255;
        }
    }
}

int main() {

	// Open file and object initialization
	CImg<data_t> srcImage(SOURCE_IMG); // converts Image into array of consecutively stored Red, Green and Blue pixels

	filter_args_t filter_args;
    data_t *pDstImage;


	/***************************************************
	 *   Variables initialization.
	 *   - Prepare variables for the algorithm
	 *   - This is NOT included in the benchmark time
	 */

	srcImage.display(); // Displays the source image
	uint width = srcImage.width();// Getting information from the source image
	uint height = srcImage.height();	
	uint nComp = srcImage.spectrum();// source image number of components

	// Calculating image size in pixels
	filter_args.pixelCount = width * height;

    // number of FULL packets that fit in the array
	const int VECTOR_SIZE = filter_args.pixelCount;
    filter_args.nPackets = (VECTOR_SIZE * sizeof(float)/sizeof(__m256));


	// Allocate memory space for destination image components
    //! In our case, alligned memory access is not needed since we use loadu and storeu operations
	pDstImage = (data_t *) malloc (filter_args.pixelCount * nComp * sizeof(data_t)); // actual memory needed for raw image
	if (pDstImage == NULL) {
		perror("Allocating destination image");
		exit(-2);
	}

	// Pointers to the componet arrays of the source image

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

		
    // Creating a new image object with filter applied
	CImg<data_t> dstImage(pDstImage, width, height, 1, nComp);

	// Store destination image in disk
	dstImage.save(DESTINATION_IMG); 

	// Display destination image
	dstImage.display();
	
	// Free memory
	free(pDstImage);

	return 0;
}