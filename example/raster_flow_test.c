/*
 * Raster-flow test: outer;two-holes;rot30;scale(-1,1);clip
 *
 * Verifies that the nanosvg rasterizer correctly handles:
 * 1. Shapes with holes (holes stay transparent)
 * 2. Rotation (30 degrees)
 * 3. Non-uniform negative scale via SVG transform scale(-1,1)
 * 4. Clipping to request rectangle (no pixels outside)
 *
 * Build:
 *   gcc -std=c99 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -I../src \
 *       -o raster_flow_test example/raster_flow_test.c -lm
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define NANOSVG_IMPLEMENTATION
#include "nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvgrast.h"

static void write_png(const char *path, unsigned char *img, int w, int h) {
	stbi_write_png(path, w, h, 4, img, w * 4);
}

static int count_filled(unsigned char *img, int w, int h, int stride) {
	int x, y, c = 0;
	for (y = 0; y < h; y++)
		for (x = 0; x < w; x++)
			if (img[y * stride + x * 4 + 3] > 0) c++;
	return c;
}

/* ── SVG builders ────────────────────────────────────────────── */

static NSVGimage *build_basic(void) {
	const char *svg =
	    "<svg width=\"100\" height=\"100\" viewBox=\"0 0 100 100\">"
	    "<path d=\"M10,10 L90,10 L90,90 L10,90 Z "
	    "M30,30 L50,30 L50,50 L30,50 Z "
	    "M60,60 L80,60 L80,80 L60,80 Z\" "
	    "fill=\"#ff0000\" fill-rule=\"evenodd\"/>"
	    "</svg>";
	char *buf = strdup(svg);
	NSVGimage *img = nsvgParse(buf, "px", 96.0f);
	free(buf);
	return img;
}

static NSVGimage *build_rot30(void) {
	const char *svg =
	    "<svg width=\"100\" height=\"100\" viewBox=\"0 0 100 100\">"
	    "<path d=\"M10,10 L90,10 L90,90 L10,90 Z "
	    "M30,30 L50,30 L50,50 L30,50 Z "
	    "M60,60 L80,60 L80,80 L60,80 Z\" "
	    "fill=\"#ff0000\" fill-rule=\"evenodd\" "
	    "transform=\"rotate(30 50 50)\"/>"
	    "</svg>";
	char *buf = strdup(svg);
	NSVGimage *img = nsvgParse(buf, "px", 96.0f);
	free(buf);
	return img;
}

static NSVGimage *build_scale_neg1_1(void) {
	const char *svg =
	    "<svg width=\"100\" height=\"100\" viewBox=\"0 0 100 100\">"
	    "<path d=\"M10,10 L90,10 L90,90 L10,90 Z "
	    "M30,30 L50,30 L50,50 L30,50 Z "
	    "M60,60 L80,60 L80,80 L60,80 Z\" "
	    "fill=\"#ff0000\" fill-rule=\"evenodd\" "
	    "transform=\"translate(100,0) scale(-1,1)\"/>"
	    "</svg>";
	char *buf = strdup(svg);
	NSVGimage *img = nsvgParse(buf, "px", 96.0f);
	free(buf);
	return img;
}

static NSVGimage *build_rot30_scale_neg1_1(void) {
	const char *svg =
	    "<svg width=\"100\" height=\"100\" viewBox=\"0 0 100 100\">"
	    "<path d=\"M10,10 L90,10 L90,90 L10,90 Z "
	    "M30,30 L50,30 L50,50 L30,50 Z "
	    "M60,60 L80,60 L80,80 L60,80 Z\" "
	    "fill=\"#ff0000\" fill-rule=\"evenodd\" "
	    "transform=\"translate(100,0) scale(-1,1) rotate(30 50 50)\"/>"
	    "</svg>";
	char *buf = strdup(svg);
	NSVGimage *img = nsvgParse(buf, "px", 96.0f);
	free(buf);
	return img;
}

/* ── non-zero fill rule variants ─────────────────────────────── */
/* Holes with opposite winding direction for non-zero fill */

static NSVGimage *build_nonzero(void) {
	const char *svg =
	    "<svg width=\"100\" height=\"100\" viewBox=\"0 0 100 100\">"
	    "<path d=\"M10,10 L90,10 L90,90 L10,90 Z "
	    "M30,30 L30,50 L50,50 L50,30 Z "
	    "M60,60 L60,80 L80,80 L80,60 Z\" "
	    "fill=\"#ff0000\" fill-rule=\"nonzero\"/>"
	    "</svg>";
	char *buf = strdup(svg);
	NSVGimage *img = nsvgParse(buf, "px", 96.0f);
	free(buf);
	return img;
}

static NSVGimage *build_nonzero_rot30(void) {
	const char *svg =
	    "<svg width=\"100\" height=\"100\" viewBox=\"0 0 100 100\">"
	    "<path d=\"M10,10 L90,10 L90,90 L10,90 Z "
	    "M30,30 L30,50 L50,50 L50,30 Z "
	    "M60,60 L60,80 L80,80 L80,60 Z\" "
	    "fill=\"#ff0000\" fill-rule=\"nonzero\" "
	    "transform=\"rotate(30 50 50)\"/>"
	    "</svg>";
	char *buf = strdup(svg);
	NSVGimage *img = nsvgParse(buf, "px", 96.0f);
	free(buf);
	return img;
}

static NSVGimage *build_nonzero_scale(void) {
	const char *svg =
	    "<svg width=\"100\" height=\"100\" viewBox=\"0 0 100 100\">"
	    "<path d=\"M10,10 L90,10 L90,90 L10,90 Z "
	    "M30,30 L30,50 L50,50 L50,30 Z "
	    "M60,60 L60,80 L80,80 L80,60 Z\" "
	    "fill=\"#ff0000\" fill-rule=\"nonzero\" "
	    "transform=\"translate(100,0) scale(-1,1)\"/>"
	    "</svg>";
	char *buf = strdup(svg);
	NSVGimage *img = nsvgParse(buf, "px", 96.0f);
	free(buf);
	return img;
}

/* ── hole-centre and filled-region checkers ─────────────────── */

/*
 * For each test we check:
 *   - hole centres (computed from geometry) are clear
 *   - outer-region points are filled
 *   - corners outside the shape are clear
 */

typedef struct {
	int x, y;
} point;

static int all_clear(unsigned char *img, int stride, const point *pts, int n) {
	for (int i = 0; i < n; i++)
		if (img[pts[i].y * stride + pts[i].x * 4 + 3] > 0)
			return 0;
	return 1;
}

static int all_filled(unsigned char *img, int stride, const point *pts, int n) {
	for (int i = 0; i < n; i++)
		if (img[pts[i].y * stride + pts[i].x * 4 + 3] == 0)
			return 0;
	return 1;
}

static int run_case(NSVGrasterizer *rast, const char *label, const char *png,
                    NSVGimage *(*build)(void),
                    const point *hole_pts, int nholes,
                    const point *fill_pts, int nfill,
                    const point *outside_pts, int nout) {
	int w = 100, h = 100, stride = w * 4;
	int ok = 1;

	NSVGimage *image = build();
	if (!image) { printf("  %-30s FAIL (parse)\n", label); return 0; }

	unsigned char *img = (unsigned char *)calloc(1, (size_t)w * h * 4);
	nsvgRasterize(rast, image, 0, 0, 1.0f, img, w, h, stride);
	write_png(png, img, w, h);

	int total = count_filled(img, w, h, stride);

	int holes_ok = all_clear(img, stride, hole_pts, nholes);
	int fill_ok  = all_filled(img, stride, fill_pts, nfill);
	int outside_ok = all_clear(img, stride, outside_pts, nout);

	printf("  %-30s total=%-6d holes=%s fill=%s outside=%s",
	       label, total,
	       holes_ok ? "OK" : "FAIL",
	       fill_ok  ? "OK" : "FAIL",
	       outside_ok ? "OK" : "FAIL");

	if (!holes_ok || !fill_ok || !outside_ok) {
		printf("  ** FAIL **");
		ok = 0;
	}
	printf("\n");

	free(img);
	nsvgDelete(image);
	return ok;
}

int main(void) {
	NSVGrasterizer *rast = nsvgCreateRasterizer();
	int passed = 0, failed = 0;

	/* Common outside-corner points (shape is within [10,90]x[10,90]) */
	const point outside_corners[] = {{5,5}, {95,5}, {5,95}, {95,95}};

	printf("=== Raster-flow: outer;two-holes;rot30;scale(-1,1);clip ===\n\n");

	/* ── even-odd ────────────────────────────────────────── */

	printf("── even-odd fill rule ──\n");

	{
		/* Basic: holes at (40,40) and (70,70) */
		const point holes[] = {{40,40}, {70,70}};
		const point fills[] = {{50,20}, {20,60}, {80,30}, {50,80}};
		if (run_case(rast, "basic", "rf_basic.png",
		             build_basic,
		             holes, 2, fills, 4, outside_corners, 4))
			passed++; else failed++;
	}

	{
		/* rot30: hole centres roughly at (46,36) and (57,77) */
		const point holes[] = {{46,36}, {57,77}};
		const point fills[] = {{50,50}}; /* center is between holes, filled */
		if (run_case(rast, "rot30", "rf_rot30.png",
		             build_rot30,
		             holes, 2, fills, 1, outside_corners, 4))
			passed++; else failed++;
	}

	{
		/* scale(-1,1) + translate(100,0):
		   hole1 (30-50,30-50) -> (70-50,30-50) = (50,30)-(70,50), ctr (60,40)
		   hole2 (60-80,60-80) -> (40-20,60-80) = (20,60)-(40,80), ctr (30,70) */
		const point holes[] = {{60,40}, {30,70}};
		const point fills[] = {{50,20}, {80,60}, {10,70}, {50,80}};
		if (run_case(rast, "scale(-1,1)", "rf_scale_neg1_1.png",
		             build_scale_neg1_1,
		             holes, 2, fills, 4, outside_corners, 4))
			passed++; else failed++;
	}

	{
		/* rot30 + scale(-1,1):
		   First rotate around (50,50) then scale(-1,1) then translate(100,0).
		   Hole1 orig ctr (40,40):
		     rot: dx=-10,dy=-10 -> rx=-3.66,ry=-13.66 -> (46.34,36.34)
		     scale(-1,1): x=100-46.34=53.66, y=36.34
		   Hole2 orig ctr (70,70):
		     rot: dx=20,dy=20 -> rx=7.32,ry=27.32 -> (57.32,77.32)
		     scale(-1,1): x=100-57.32=42.68, y=77.32 */
		const point holes[] = {{54,36}, {43,77}};
		const point fills[] = {{50,50}};
		if (run_case(rast, "rot30+scale(-1,1)", "rf_rot30_scale_neg1_1.png",
		             build_rot30_scale_neg1_1,
		             holes, 2, fills, 1, outside_corners, 4))
			passed++; else failed++;
	}

	/* ── non-zero ────────────────────────────────────────── */

	printf("\n── non-zero fill rule ──\n");

	{
		/* non-zero with correct (opposite) winding */
		const point holes[] = {{40,40}, {70,70}};
		const point fills[] = {{50,20}, {20,60}};
		if (run_case(rast, "nonzero-basic", "rf_nz_basic.png",
		             build_nonzero,
		             holes, 2, fills, 2, outside_corners, 4))
			passed++; else failed++;
	}

	{
		const point holes[] = {{46,36}, {57,77}};
		const point fills[] = {{50,50}};
		if (run_case(rast, "nonzero-rot30", "rf_nz_rot30.png",
		             build_nonzero_rot30,
		             holes, 2, fills, 1, outside_corners, 4))
			passed++; else failed++;
	}

	{
		const point holes[] = {{60,40}, {30,70}};
		const point fills[] = {{50,20}, {80,60}};
		if (run_case(rast, "nonzero-scale(-1,1)", "rf_nz_scale.png",
		             build_nonzero_scale,
		             holes, 2, fills, 2, outside_corners, 4))
			passed++; else failed++;
	}

	/* ── clip boundary tests ─────────────────────────────── */

	printf("\n── clip / boundary tests ──\n");

	{
		/* Shape that extends beyond viewport entirely */
		const char *svg =
		    "<svg width=\"64\" height=\"64\" viewBox=\"0 0 64 64\">"
		    "<path d=\"M-10,-10 L74,-10 L74,74 L-10,74 Z "
		    "M20,20 L44,20 L44,44 L20,44 Z\" "
		    "fill=\"#ff0000\" fill-rule=\"evenodd\"/>"
		    "</svg>";
		char *buf = strdup(svg);
		NSVGimage *image = nsvgParse(buf, "px", 96.0f);
		free(buf);
		int w = 64, h = 64, stride = w * 4;
		unsigned char *img = (unsigned char *)calloc(1, (size_t)w * h * 4);
		nsvgRasterize(rast, image, 0, 0, 1.0f, img, w, h, stride);
		write_png("rf_clip_large.png", img, w, h);

		/* The shape extends beyond the viewport on all sides.
		   All pixels should be filled except the hole.
		   Check: corners are filled, hole center is clear. */
		int ok = 1;
		if (!img[0 * stride + 0 * 4 + 3])        { ok = 0; printf("  corner(0,0) missing\n"); }
		if (!img[0 * stride + 63 * 4 + 3])       { ok = 0; printf("  corner(63,0) missing\n"); }
		if (!img[63 * stride + 0 * 4 + 3])       { ok = 0; printf("  corner(0,63) missing\n"); }
		if (!img[63 * stride + 63 * 4 + 3])      { ok = 0; printf("  corner(63,63) missing\n"); }
		if (img[32 * stride + 32 * 4 + 3])       { ok = 0; printf("  hole center (32,32) filled!\n"); }
		int total = count_filled(img, w, h, stride);
		printf("  %-30s total=%-6d corners=%s hole=%s\n",
		       "clip-large-shape", total,
		       ok ? "OK" : "FAIL",
		       ok ? "OK" : "FAIL");
		if (ok) passed++; else failed++;
		free(img);
		nsvgDelete(image);
	}

	{
		/* Shape exactly at bitmap boundary (0,0)-(64,64) */
		const char *svg =
		    "<svg width=\"64\" height=\"64\" viewBox=\"0 0 64 64\">"
		    "<path d=\"M0,0 L64,0 L64,64 L0,64 Z "
		    "M20,20 L44,20 L44,44 L20,44 Z\" "
		    "fill=\"#ff0000\" fill-rule=\"evenodd\"/>"
		    "</svg>";
		char *buf = strdup(svg);
		NSVGimage *image = nsvgParse(buf, "px", 96.0f);
		free(buf);
		int w = 64, h = 64, stride = w * 4;
		unsigned char *img = (unsigned char *)calloc(1, (size_t)w * h * 4);
		nsvgRasterize(rast, image, 0, 0, 1.0f, img, w, h, stride);
		write_png("rf_clip_exact.png", img, w, h);

		/* Shape exactly fills bitmap. All pixels should be set (evenodd
		   with one hole). Expected: 64*64 - 24*24 = 3520 */
		int ok = 1;
		int total = count_filled(img, w, h, stride);
		int expect = 64*64 - 24*24;
		if (total != expect) { ok = 0; printf("  total=%d expect=%d\n", total, expect); }
		if (img[32 * stride + 32 * 4 + 3])      { ok = 0; printf("  hole filled!\n"); }
		printf("  %-30s total=%-6d expect=%-6d %s\n",
		       "clip-exact-boundary", total, expect, ok ? "OK" : "FAIL");
		if (ok) passed++; else failed++;
		free(img);
		nsvgDelete(image);
	}

	/* ── negative uniform scale via rasterizer ───────────── */

	printf("\n── rasterizer negative uniform scale ──\n");

	{
		/* scale=-1 + translate(100,100) = mirror both axes.
		   Outer (10,10)-(90,90) stays (10,10)-(90,90) (symmetric).
		   Hole1 (30,30)-(50,50) -> (50,50)-(70,70), ctr (60,60)
		   Hole2 (60,60)-(80,80) -> (20,20)-(40,40), ctr (30,30) */
		NSVGimage *image = build_basic();
		int w = 100, h = 100, stride = w * 4;
		unsigned char *img = (unsigned char *)calloc(1, (size_t)w * h * 4);
		nsvgRasterize(rast, image, 100, 100, -1.0f, img, w, h, stride);
		write_png("rf_neg_uniform_scale.png", img, w, h);

		int ok = 1;
		if (img[60 * stride + 60 * 4 + 3]) { ok = 0; printf("  hole1 (60,60) filled!\n"); }
		if (img[30 * stride + 30 * 4 + 3]) { ok = 0; printf("  hole2 (30,30) filled!\n"); }
		if (!img[50 * stride + 20 * 4 + 3]) { ok = 0; printf("  outer (50,20) missing!\n"); }
		int total = count_filled(img, w, h, stride);
		printf("  %-30s total=%-6d holes=%s fill=%s\n",
		       "neg-uniform-scale", total,
		       ok ? "OK" : "FAIL",
		       ok ? "OK" : "FAIL");
		if (ok) passed++; else failed++;
		free(img);
		nsvgDelete(image);
	}

	nsvgDeleteRasterizer(rast);

	printf("\n══════════════════════════════════════════\n");
	printf("  %d passed, %d failed\n", passed, failed);
	return failed ? 1 : 0;
}
