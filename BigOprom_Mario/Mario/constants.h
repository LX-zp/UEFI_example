/**
 * @file
 * @brief Program constants for Super Mario Bros. UEFI port.
 */
#ifndef CONSTANTS_H
#define CONSTANTS_H

/**
 * Application title.
 */
#define APP_TITLE L"Super Mario Bros."

/**
 * Width of the virtual screen in pixels.
 */
#define RENDER_WIDTH  256

/**
 * Height of the virtual screen in pixels.
 */
#define RENDER_HEIGHT 240

/**
 * Milliseconds per second.
 */
#define MS_PER_SEC 1000

/**
 * Target frame rate (frames per second).
 */
#define FRAME_RATE 60

/**
 * Microseconds per frame at 60 FPS (16667 us).
 */
#define US_PER_FRAME 16667

#endif // CONSTANTS_H
