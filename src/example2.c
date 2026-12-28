// NOTE: Code so far is only a test for the first step of the object detection algorithm 

#define _POSIX_C_SOURCE 199309L
#define LOOP 10
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "../3rdParty/fast-edge/imageio.h"
#include "../3rdParty/fast-edge/fast-edge.h"
#include "imgChecker.h"
#include "raylib.h"
#define SCREENW 1280
#define SCREENH 720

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
	FILE *edgeDetectedOutput = fopen("edgeDetectedOutput.ppm", "wb");

	if (img == NULL || imgcheck == NULL || differienceOutput == NULL || edgeDetectedOutput == NULL) { printf("File not successfully opened\n"); goto FileCloseError; }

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

	Image difference = { 
		.width = imgSize.x, 
		.height = imgSize.y, 
		.data = calloc(imgSize.x * imgSize.y, sizeof(uint8_t)),
		.format = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE,
		.mipmaps = 1
	};
	Image imgImg = { 
		.width = imgSize.x, 
		.height = imgSize.y, 
		.data = imgBuffer,
		.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8,
		.mipmaps = 1
	};
	Image imgcheckImg = { 
		.width = imgSize.x, 
		.height = imgSize.y, 
		.data = imgcheckBuffer,
		.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8,
		.mipmaps = 1
	};
	struct image differenceFEImg = {
		.pixel_data = difference.data,
		.width = imgSize.x,
		.height = imgSize.y
	};
	Texture2D diffTex;

	uint64_t i = 0;
	char testNum[256];
	char testTime[256];
	InitWindow(SCREENW, SCREENH, "Live ILABOT Example using Raylib");
	diffTex = LoadTextureFromImage(difference);
	ToggleFullscreen();
	while (!WindowShouldClose()) {
		double startTime = get_time_ms();

		checkImages(imgBuffer, imgcheckBuffer, difference.data, imgSize);
		double elapsedTime = get_time_ms() - startTime;

		//findBorder(difference.pixel_data);
		// ^^ Uncomment when findBorder is complete
		
		UpdateTexture(diffTex, difference.data);

		BeginDrawing();
		ClearBackground(RAYWHITE);
		sprintf(testNum, "Test Number %lu", i);
		sprintf(testTime, "Test Time: %0.6f", elapsedTime);
		DrawText(testNum, 10, 10, 20, BLACK);
		DrawText(testTime, 10, 40, 20, BLACK);
		DrawTextureEx(diffTex, (Vector2){200, 200}, 0, 0.5, WHITE);
		//DrawImageFromRawDataGray(difference.data, imgSize, (vector2){200, 200});
		DrawFPS(10, 70);
		EndDrawing();

		++i;
	}
	UnloadTexture(diffTex);
	CloseWindow();

	// Write pgm files
	fprintf(differienceOutput, "P5\n%d %d\n255\n", imgSize.x, imgSize.y);
	if (fwrite(difference.data, 1, (size_t)imgSize.x * imgSize.y, differienceOutput) != (size_t)imgSize.x * imgSize.y) {
		printf("error writing pgm pixels");
		goto FileCloseError;
	}

	// close the files
	free(imgBuffer);
	free(imgcheckBuffer);
	free(difference.data);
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
	if (difference.data) free(difference.data);
	return 1;
}
