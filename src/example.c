// NOTE: Code so far is only a test for the first step of the object detection algorithm 

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include "../3rdParty/fast-edge/imageio.h"
#include "../3rdParty/fast-edge/fast-edge.h"
#include "imgChecker.h"

//#define GAUSSIAN 
// ^^^ Uncommment this block to do gaussian noise reduction (WARINING: This is VERY slow)

// Windows Compatibility
#ifdef _WIN32
	#define WIN32_LEAN_AND_MEAN
	#define NOGDI
	#include <windows.h>
	#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
	#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
	#endif
	#define CURRENT "imgSrc\\current.bmp"
	#define PREV "imgSrc\\prev.bmp"
	#define WINDOWS 1

	double get_time_ms(void) {
		LARGE_INTEGER freq, count;
		QueryPerformanceFrequency(&freq);
		QueryPerformanceCounter(&count);
		return (double)count.QuadPart / (double)freq.QuadPart * 1000.0;
	}
#else
	#include <time.h>
	#define CURRENT "imgSrc/current.bmp"
	#define PREV "imgSrc/prev.bmp"
	#define WINDOWS 0

	double get_time_ms(void) {
		struct timespec ts;
		clock_gettime(CLOCK_MONOTONIC, &ts);
		return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
	}

#endif

int main(int argc, char **argv) {
	char *endptr;
	errno = 0; 

	if (argc != 3) {
		printf("ERROR\nUsage: ilabot [y/N to fast-edge] [number of loops]\n");
		return 1;
	}

	const unsigned long LOOP = strtol(argv[2], &endptr, 10); 
	bool fastEdgeDetect = argv[1][0] == 'y' || argv[1][0] == 'Y' ? true : false;

	// Check for conversion errors
	if (endptr == argv[2]) {
		printf("ERROR\nUsage: ilabot [number of loops]\n");
		return 1;
	} else if (*endptr != '\0') {
		printf("ERROR\nUsage: ilabot [number of loops]\n");
		return 1;
	}

	// Windows Compatibility
	#if WINDOWS
	SetConsoleOutputCP(CP_UTF8);
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD dwMode = 0;
	if (GetConsoleMode(hOut, &dwMode)) {
		SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
	}
	#endif


	// open test files
	FILE *img = fopen(CURRENT, "rb");
	FILE *imgcheck = fopen(PREV, "rb");
	FILE *differenceOutput = fopen("differenceOutput.ppm", "wb");
	FILE *edgeDetectedOutput = NULL;
	if (fastEdgeDetect) {
		edgeDetectedOutput = fopen("edgeDetectedOutput.ppm", "wb");
	}
	FILE *timeOutput = fopen("timeOutput.csv", "w");
	if (((img == NULL || imgcheck == NULL || differenceOutput == NULL || edgeDetectedOutput == NULL || timeOutput == NULL) && fastEdgeDetect) || (img == NULL || imgcheck == NULL || differenceOutput == NULL || timeOutput == NULL)) { 
		printf("File not successfully opened\n"); goto FileCloseError; 
	}

	// Image Processing Code
	// Load Image into Buffer
	uint8_t imgHeaderBuffer[0x20];
	size_t bytesRead = fread(imgHeaderBuffer, 1, 0x20, img);
	if (bytesRead == 0) { printf("Error reading from file\n"); goto FileCloseError; }

	if (imgHeaderBuffer[0] != 'B' || imgHeaderBuffer[1] != 'M') {
		printf("current is not a BMP file\n");
		goto FileCloseError;
	}
	
	// Define img Specifications
	vector2 imgSize;
	uint32_t startimg = *(uint32_t*)&imgHeaderBuffer[0x0A];
	imgSize.x = *(uint32_t*)&imgHeaderBuffer[0x12];
	imgSize.y = *(uint32_t*)&imgHeaderBuffer[0x16];

	// Send img to be put into a buffer
	uint8_t *imgBuffer;
	imgBuffer = malloc(sizeof(uint8_t) * imgSize.x * imgSize.y * 3);
	if (!imgBuffer) { printf("Could not allocate space\n"); goto FileCloseError; }
	if (readBmpPixels(img, startimg, imgSize, imgBuffer)) { printf("Error reading bmp file\n"); goto FileCloseError; }

	// Load imgcheck into Buffer
	bytesRead = fread(imgHeaderBuffer, 1, 0x20, imgcheck);
	if (bytesRead == 0) { printf("Error reading from file\n"); free(imgBuffer); goto FileCloseError; }

	if (imgHeaderBuffer[0] != 'B' || imgHeaderBuffer[1] != 'M') {
		printf("prev is not a bitmap file\n");
		free(imgBuffer);
		goto FileCloseError;
	}
	
	// Define imgcheck Specifications
	vector2 imgcheckSize;
	uint32_t startimgcheck = *(uint32_t*)&imgHeaderBuffer[0x0A];
	imgcheckSize.x = *(uint32_t*)&imgHeaderBuffer[0x12];
	imgcheckSize.y = *(uint32_t*)&imgHeaderBuffer[0x16];

	// Send imgcheck to be put into a buffer
	uint8_t *imgcheckBuffer;
	imgcheckBuffer = malloc(sizeof(uint8_t) * imgcheckSize.x * imgcheckSize.y * 3);
	if (!imgcheckBuffer) { printf("Could not allocate space\n"); goto FileCloseError; }
	if (readBmpPixels(imgcheck, startimgcheck, imgcheckSize, imgcheckBuffer)) { printf("Error reading bmp file\n"); goto FileCloseError; }

	if (imgSize.x != imgcheckSize.x || imgSize.y != imgcheckSize.y) {
		printf("bmp dimensions do not match\n");
		goto FileCloseError;
	}

	struct image difference = { .width = imgSize.x, .height = imgSize.y, .pixel_data = NULL };
	struct image sobel = { .width = imgSize.x, .height = imgSize.y, .pixel_data = NULL };
	struct image edgeDetected = { .width = imgSize.x, .height = imgSize.y, .pixel_data = NULL };

	difference.pixel_data = calloc((size_t)imgSize.x * imgSize.y, 1);
	if (!difference.pixel_data) { printf("Could not allocate space\n"); goto FileCloseError; }
	sobel.pixel_data = calloc((size_t)imgSize.x * imgSize.y, 1);
	if (!sobel.pixel_data) { printf("Could not allocate space\n"); goto FileCloseError; }
	edgeDetected.pixel_data = fastEdgeDetect ? calloc((size_t)imgSize.x * imgSize.y, 1) : NULL;
	if (!edgeDetected.pixel_data && fastEdgeDetect) { printf("Could not allocate space\n"); goto FileCloseError; }

	int *g = malloc(sizeof(int) * (size_t)imgSize.x * imgSize.y);
	int *dir = malloc(sizeof(int) * (size_t)imgSize.x * imgSize.y);

	double *checkTime = malloc(LOOP * sizeof(double));
	double *sobelTime = malloc(LOOP * sizeof(double));
	double *nmsTime = malloc(LOOP * sizeof(double));
	double *hysteresisTime = malloc(LOOP * sizeof(double));
	double *totalTime = malloc(LOOP * sizeof(double));

	for (unsigned long i = 0; i < LOOP; ++i) {

		double preTime = get_time_ms();
		double startTime = get_time_ms();

		checkImages(imgBuffer, imgcheckBuffer, difference.pixel_data, imgSize);
		double elapsedTime = get_time_ms() - startTime;
		checkTime[i] = elapsedTime;
		startTime = get_time_ms();

		//vector2 firstPoint = scanLine(&difference);
		//printf("x: %d, y: %d\n", firstPoint.x, firstPoint.y);
		//findBorder(difference.pixel_data);
		// ^^ Uncomment when findBorder i ready
	
		if (fastEdgeDetect) {
			#ifdef GAUSSIAN
			gaussian_noise_reduce(&difference, &sobel);
			#else
			sobel = difference;
			#endif

			calc_gradient_sobel(&sobel, g, dir);
			elapsedTime = get_time_ms() - startTime;
			sobelTime[i] = elapsedTime;
			startTime = get_time_ms();
		
			non_max_suppression(&sobel, g, dir);
			elapsedTime = get_time_ms() - startTime;
			nmsTime[i] = elapsedTime;
			startTime = get_time_ms();

			hysteresis(100, 40, &sobel, &edgeDetected);
			elapsedTime = get_time_ms() - startTime;
			hysteresisTime[i] = elapsedTime;
	
		}
		// Calculate and print elapsed time 
		double totalElapsedTime = get_time_ms() - preTime;
		totalTime[i] = totalElapsedTime;
	}

	double checkTimeAvg, sobelTimeAvg, nmsTimeAvg, hysteresisTimeAvg, totalTimeAvg;
	if (fastEdgeDetect) {
		fprintf(timeOutput, "Iteration,Difference check (ms),Sobel (ms),Non-Max-Suppression (ms),Hysteresis (ms),total (ms)\n");
	} else {
		fprintf(timeOutput, "Iteration,Difference check (ms),total (ms)\n");
	}
	for (unsigned long int i = 0; i < LOOP; ++i) {
		if (fastEdgeDetect) {
			fprintf(timeOutput, "%lu,%f,%f,%f,%f,%f\n", i, checkTime[i], sobelTime[i], nmsTime[i], hysteresisTime[i], totalTime[i]);
			checkTimeAvg += checkTime[i];
			sobelTimeAvg += sobelTime[i];
			nmsTimeAvg += nmsTime[i];
			hysteresisTimeAvg += hysteresisTime[i];
			totalTimeAvg += totalTime[i];
		} else {
			fprintf(timeOutput, "%lu,%f,%f\n", i, checkTime[i], totalTime[i]);
			checkTimeAvg += checkTime[i];
			totalTimeAvg += totalTime[i];
		}
	}
	volatile uint64_t sink = 0;
	for (int i = 0; i < imgSize.x * imgSize.y; i++) {
    	sink += difference.pixel_data[i];
	}
	printf("checksum: %llu\n", (unsigned long long)sink);
	checkTimeAvg /= LOOP;
	if (fastEdgeDetect) {sobelTimeAvg /= LOOP;}
	if (fastEdgeDetect) {nmsTimeAvg /= LOOP;}
	if (fastEdgeDetect) {hysteresisTimeAvg /= LOOP;}
	totalTimeAvg /= LOOP;
	if (fastEdgeDetect) {
		fprintf(timeOutput, "average,%f,%f,%f,%f,%f\n", checkTimeAvg, sobelTimeAvg, nmsTimeAvg, hysteresisTimeAvg, totalTimeAvg);
		printf("Repeated %lu times\nCheck time average: %f\nSobel time average: %f\nNMS time average: %f\nHysteresis time average: %f\nTotal time average: %f\n", LOOP, checkTimeAvg, sobelTimeAvg, nmsTimeAvg, hysteresisTimeAvg, totalTimeAvg);
	} else {
		fprintf(timeOutput, "average,%f,%f\n", checkTimeAvg, totalTimeAvg);
		printf("Repeated %lu times\nCheck time average: %f\nTotal time average: %f\n", LOOP, checkTimeAvg, totalTimeAvg);
	}

	// Write pgm files
	fprintf(differenceOutput, "P5\n%d %d\n255\n", imgSize.x, imgSize.y);
	if (fwrite(difference.pixel_data, 1, (size_t)imgSize.x * imgSize.y, differenceOutput) != (size_t)imgSize.x * imgSize.y) {
		printf("error writing pgm pixels");
		goto FileCloseError;
	}
	if (fastEdgeDetect) {
		fprintf(edgeDetectedOutput, "P5\n%d %d\n255\n", imgSize.x, imgSize.y);
		if (fwrite(edgeDetected.pixel_data, 1, (size_t)imgSize.x * imgSize.y, edgeDetectedOutput) != (size_t)imgSize.x * imgSize.y) {
			printf("error writing pgm pixels");
			goto FileCloseError;
	
		}
	}

	// close the files
	free(imgBuffer);
	free(imgcheckBuffer);
	free(difference.pixel_data);
	free(edgeDetected.pixel_data);
	fclose(imgcheck);
	fclose(img);
	fclose(differenceOutput);
	if (edgeDetectedOutput) {fclose(edgeDetectedOutput);}
	return 0;

	// Closing files if there is an error
	FileCloseError:
	if (imgcheck) fclose(imgcheck);
	if (img) fclose(img);
	if (differenceOutput) fclose(differenceOutput);
	if (edgeDetectedOutput) fclose(edgeDetectedOutput);
	if (imgBuffer) free(imgBuffer);
	if (imgcheckBuffer) free(imgcheckBuffer);
	if (difference.pixel_data) free(difference.pixel_data);
	if (edgeDetected.pixel_data) free(edgeDetected.pixel_data);
	return 1;
}
