#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <omp.h>
#include "../3rdParty/fast-edge/imageio.h"
#define MAX(a, b) a > b ? a : b
#define DIFF_LIM 2
#define DIFF_SHIFT 5

typedef struct {
	int x, y;
} vector2;

typedef struct {
	float x, y;
} vector2f;

// Reads a bmp file of imgsize into buffer, starting from pixelOffset
static inline int readBmpPixels(FILE *file, uint32_t pixelOffset, vector2 imgSize, uint8_t *buffer) {
	size_t rowBytes = (size_t)imgSize.x * 3;
	size_t rowStride = (rowBytes + 3) & ~(size_t)3;
	uint8_t *row = malloc(rowStride);
	if (!row) { return -1; }

	if (fseek(file, (long)pixelOffset, SEEK_SET) != 0) {free(row); return -1; }
	
	for (int pixelRow = 0; pixelRow < imgSize.y; ++pixelRow) {
		if (fread(row, 1, rowStride, file) != rowStride) { free(row); return -1; }
		for (int pixelColumn = 0; pixelColumn < imgSize.x; ++pixelColumn) {
			size_t rowPixelIndex = pixelColumn * 3;
			size_t bufferIndex = ((imgSize.y - 1 - pixelRow) * imgSize.x + pixelColumn) * 3;

			buffer[bufferIndex + 0] = row[rowPixelIndex + 2];
			buffer[bufferIndex + 1] = row[rowPixelIndex + 1];
			buffer[bufferIndex + 2] = row[rowPixelIndex + 0];
		}
	}
	free(row);
	return 0;
}

// Compares two images, img and imgcheck, each of size imgSize, and reads the differences into difference
static inline void checkImages(uint8_t *img, uint8_t *imgcheck, uint8_t *difference, vector2 imgSize) {
	size_t pixelTotal = (size_t)imgSize.x * (size_t)imgSize.y;
	
	#pragma omp parallel for schedule(static) num_threads(4)
	for (size_t i = 0; i < pixelTotal; ++i) {
        size_t idx = i * 3;

		uint32_t imgR = img[idx + 0], imgB = img[idx + 1], imgG = img[idx + 2];
		uint32_t imgCheckR = imgcheck[idx + 0], imgCheckB = imgcheck[idx + 1], imgCheckG = imgcheck[idx + 2];

		uint32_t imgDiffR = imgR > imgCheckR ? imgR - imgCheckR : imgCheckR - imgR;
		uint32_t imgDiffG = imgG > imgCheckG ? imgG - imgCheckG : imgCheckG - imgG;
		uint32_t imgDiffB = imgB > imgCheckB ? imgB - imgCheckB : imgCheckB - imgB; 
	
		uint32_t maxDiff = MAX(MAX(imgDiffR, imgDiffG), imgDiffB); 
        uint32_t val = (maxDiff > DIFF_LIM) ? ((maxDiff - DIFF_LIM) << DIFF_SHIFT) : 0;

        difference[i] = (val > 255u) ? 255u : (uint8_t)val;
		}
}

//Scans the Image for the first point it finds
static inline vector2 scanLine(struct image *img) {
	vector2 ret;
	for (int i = 0; i < img->width; ++i) {
		#pragma omp parallel for schedule(static) num_threads(4)
		for (int j = 0; j < img->height; ++j) {
			if (img->pixel_data[i + j * img->width] != 0) {
				ret = (vector2){i, j};
			}
		}
	}
	return ret;
}


typedef struct {
	vector2f *vertices;
	size_t vertexCount, capacity;
} Polygon;

// Polygon functions
static inline void initPolygon(Polygon *polygon) {
	polygon->vertices = NULL;
	polygon->vertexCount = 0;
	polygon->capacity = 0;
}
static inline int pushPolygon(Polygon *polygon, vector2f vertex) {
	if (polygon->vertexCount >= polygon->capacity) {
		size_t newCap = polygon->capacity == 0 ? 8 : polygon->capacity * 2;
		
		vector2f *temp = realloc(polygon->vertices, newCap * sizeof(vector2f));
		if (!temp) { return -1; }
		polygon->vertices = temp;
		polygon->capacity = newCap;
	}
	polygon->vertices[polygon->vertexCount] = vertex;
	++polygon->vertexCount;
	return 0;
}
static inline void freePolygon(Polygon *polygon) {
	free(polygon->vertices);
	polygon->vertices = NULL;
	polygon->vertexCount = 0;
	polygon->capacity = 0;
}

