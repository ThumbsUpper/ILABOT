#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
	int x, y;
} Vector2;
typedef struct {
	float x, y;
} Vector2f;

// Reads a bmp file of imgsize into buffer, starting from pixelOffset
static inline int readBmpPixels(FILE *file, uint32_t pixelOffset, Vector2 imgSize, uint8_t *buffer) {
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
static inline void checkImages(uint8_t *img, uint8_t *imgcheck, uint8_t *difference, Vector2 imgSize) {
	size_t pixelTotal = (size_t)imgSize.x * (size_t)imgSize.y;
	for (size_t i = 0; i < pixelTotal; ++i) {
        size_t idx = i * 3;
		uint8_t rgb[3] = {
        	((img[idx + 0] > imgcheck[idx + 0])
        	? img[idx + 0] - imgcheck[idx + 0]
        	: imgcheck[idx + 0] - img[idx + 0]),
        	((img[idx + 1] > imgcheck[idx + 1])
        	? img[idx + 1] - imgcheck[idx + 1]
        	: imgcheck[idx + 1] - img[idx + 1]),
        	((img[idx + 2] > imgcheck[idx + 2])
        	? img[idx + 2] - imgcheck[idx + 2]
        	: imgcheck[idx + 2] - img[idx + 2])
		};

        difference[i] = (uint8_t)((rgb[0] * 299 + rgb[1] * 587 + rgb[2] * 114 + 500) / 1000);
	}
}
