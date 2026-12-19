#if !defined(PALADIN_PLATFORM_H)
/**
 * @file paladin_platform.h
 * @brief Shared between platform and game, behaves as the main link between the two, I think...
 *
 * From my not perfect understanding this header has 3 sections. 1 has just definitions shared
 * between the platform and game layer, think asserts, macros and such.
 * The second part is reserved for services that the platform layer provides for
 * the game , and the third is the services that the game provides for the platform layer.
 *
 * By services we mean just functions.
 */

#include <stdint.h>

#define internal static
#define local_persist static
#define global_variable static

#define Pi32 3.14159265359f

typedef int8_t int8;
typedef int16_t int16;
typedef int32_t int32;
typedef int64_t int64;
typedef int32 bool32;

typedef uint8_t uint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint64_t uint64;

typedef float real32;
typedef double real64;

#define Kilobytes(Value) ((Value) * 1024LL)
#define Megabytes(Value) (Kilobytes(Value) * 1024LL)
#define Gigabytes(Value) (Megabytes(Value) * 1024LL)
#define Terabytes(Value) (Gigabytes(Value) * 1024LL)

#define ArrayCount(array) (sizeof(array) / sizeof(array[1]))

typedef struct read_file_result
{
    void *bytes;
    uint64 fileSize;

} read_file_result;

/*
  NOTE: Services that the platform layer provides to the game:
*/

// Here we may use some define typedef voodoo magic but I first have
// to understand how and why to do it.

// This is basically a link between the function declaration and the type declaration.
// The define is for the function declaration, you will only see the macro used there
// the typedef is for any structs or solo declarations where you want to use a function
// pointer.
// Without this when you want to change the signature you need to change both the
// declaration and all the places it is found in a struct or standalone.
#define DEBUG_WIN32_READ_ENTIRE_FILE(name) read_file_result name(char *fileName) 
typedef DEBUG_WIN32_READ_ENTIRE_FILE(debug_win32_read_entire_file);

#define DEBUG_WIN32_FREE_FILE_MEMORY(name) void name(void *bytes)
typedef DEBUG_WIN32_FREE_FILE_MEMORY(debug_win32_free_file_memory);

#define DEBUG_WIN32_WRITE_ENTIRE_FILE(name) bool32 name(char *fileName, uint32 fileSize, void *memory)
typedef DEBUG_WIN32_WRITE_ENTIRE_FILE(debug_win32_write_entire_file);


/*
  NOTE: Services that the game provides to the platform layer:
*/

typedef struct offscreen_buffer
{
    void *memory;
    int32 width;
    int32 height;
    int32 bytesPerPixel;
    int32 stride;
} offscreen_buffer;

typedef struct game_button_state
{
    int32 halfTransitionCount;
    bool32 endedDown;
} game_button_state;

typedef struct game_input
{
    union {
        game_button_state buttons[4];
        struct
        {
            game_button_state up;
            game_button_state down;
            game_button_state left;
            game_button_state right;
        };
    };

    real32 dTForFrame;
} game_input;




#define PALADIN_PLATFORM_H
#endif
