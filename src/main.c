// NOTE: Code so far is only a test for the first step of the object detection algorithm 

#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "../3rdParty/fast-edge/imageio.h"
#include "../3rdParty/fast-edge/fast-edge.h"
#include "imgChecker.h"

// Windows Compatibility
#ifdef _WIN32
	#define WIN32_LEAN_AND_MEAN
	#define NOGDI
	#include <windows.h>
	#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
	#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
	#endif
	#define CURRENT "src\\current.bmp"
	#define PREV "src\\prev.bmp"
	#define WINDOWS 1

	double get_time_ms(void) {
		LARGE_INTEGER freq, count;
		QueryPerformanceFrequency(&freq);
		QueryPerformanceCounter(&count);
		return (double)count.QuadPart / (double)freq.QuadPart * 1000.0;
	}
#else
	#include <time.h>
	#define CURRENT "src/current.bmp"
	#define PREV "src/prev.bmp"
	#define WINDOWS 0

	double get_time_ms(void) {
		struct timespec ts;
		clock_gettime(CLOCK_MONOTONIC, &ts);
		return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
	}

#endif

typedef struct {
	Vector2f *vertices;
	size_t vertexCount, capacity;
} Polygon;

// Polygon functions
void initPolygon(Polygon *polygon) {
	polygon->vertices = NULL;
	polygon->vertexCount = 0;
	polygon->capacity = 0;
}
int pushPolygon(Polygon *polygon, Vector2f vertex) {
	if (polygon->vertexCount >= polygon->capacity) {
		size_t newCap = polygon->capacity == 0 ? 8 : polygon->capacity * 2;
		
		Vector2f *temp = realloc(polygon->vertices, newCap * sizeof(Vector2f));
		if (!temp) { return -1; }
		polygon->vertices = temp;
		polygon->capacity = newCap;
	}
	polygon->vertices[polygon->vertexCount] = vertex;
	++polygon->vertexCount;
	return 0;
}
void freePolygon(Polygon *polygon) {
	free(polygon->vertices);
	polygon->vertices = NULL;
	polygon->vertexCount = 0;
	polygon->capacity = 0;
}

int main(void) {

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
	FILE *differienceOutput = fopen("differenceOutput.ppm", "wb");

	if (img == NULL || imgcheck == NULL || differienceOutput == NULL) { printf("File not successfully opened\n"); goto FileCloseError; }

	// Image Processing Code
	// Load Image into Buffer
	uint8_t imgHeaderBuffer[0x20];
	size_t bytesRead = fread(imgHeaderBuffer, 1, 0x20, img);
	if (bytesRead == 0) { printf("Error reading from file\n"); goto FileCloseError; }

	if (imgHeaderBuffer[0] != 'B' || imgHeaderBuffer[1] != 'M') {
		printf("current.bmp is not a BMP file\n");
		goto FileCloseError;
	}
	
	// Define img Specifications
	Vector2 imgSize;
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
	Vector2 imgcheckSize;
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

	uint8_t *difference = calloc((size_t)imgSize.x * imgSize.y, 1);
	if (!difference) { printf("Could not allocate space\n"); goto FileCloseError; }
	
	// Compare and write differences
	double startTime = get_time_ms();
	checkImages(imgBuffer, imgcheckBuffer, difference, imgSize);

	fprintf(differienceOutput, "P5\n%d %d\n255\n", imgSize.x, imgSize.y);
	if (fwrite(difference, 1, (size_t)imgSize.x * imgSize.y, differienceOutput) != (size_t)imgSize.x * imgSize.y) {
		printf("error writing ppm pixels");
		goto FileCloseError;
	}

	// 
	// CODE FOR EDGE DETECTION WILL BE HERE IN THE FUTURE
	//

	// Calculate and print elapsed time 
	double elapsedTime = get_time_ms() - startTime;
	printf("Elapsed time: %.2f ms\n", elapsedTime);

	// close the files
	free(imgBuffer);
	free(imgcheckBuffer);
	free(difference);
	fclose(imgcheck);
    fclose(img);
	fclose(differienceOutput);
    return 0;

	// Closing files if there is an error
	FileCloseError:
	if (imgcheck) fclose(imgcheck);
	if (img) fclose(img);
	if (differienceOutput) fclose(differienceOutput);
	if (imgBuffer) free(imgBuffer);
	if (imgcheckBuffer) free(imgcheckBuffer);
	if (difference) free(difference);
	return 1;
}