
// =====================================================================
// "hardware" simulator
// =====================================================================

#include <SDL2/SDL.h>

#define SCREEN_HIGHT   800
#define SCREEN_LENGTH  800
#define SCREEN_SCALE   2

typedef struct {
    // SDL layer
    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_Texture  *texture;

    // dimensions
    int hight;
    int length;
    int scale;

    // status
    int on;
} Screen_t;

Screen_t screen = {0};

void Screen_init(void){
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        SDL_Log("SDL_Init Error: %s", SDL_GetError());
        return;
    }

    // Create window
    SDL_Window *window = SDL_CreateWindow(
        "terminal emulator",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        SCREEN_HIGHT,
        SCREEN_LENGTH,
        0
    );
    if (!window) {
        SDL_Log("Window Error: %s", SDL_GetError());
        SDL_Quit();
        return;
    }

    // Create renderer
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        SDL_Log("Renderer Error: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return;
    }

    // --- Create a texture (256x150) ---
    SDL_Texture *texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_TARGET,
        200, 150
    );
    if (!texture) {
        SDL_Log("Texture Error: %s", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return;
    }

    // black background
    SDL_SetRenderTarget(renderer, texture);          // redirect rendering to texture
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);    
    SDL_RenderClear(renderer);

    screen.window = window;
    screen.renderer = renderer;
    screen.texture = texture;
    screen.length = SCREEN_LENGTH;
    screen.hight = SCREEN_HIGHT;
    screen.scale = SCREEN_SCALE;
    screen.on = 1;
}

void Screen_run(void){
    if(!screen.on) return;
    // draw a red rectangle inside the texture
    SDL_SetRenderDrawColor(screen.renderer, 255, 0, 0, 255);
    SDL_Rect inner = {20, 20, 160, 110};
    SDL_RenderFillRect(screen.renderer, &inner);

    SDL_SetRenderTarget(screen.renderer, NULL); // reset to window

    // --- Main loop ---
    int running = 1;
    SDL_Event event;

    int x = 100;
    int y = 100;
    int dx = 10;
    int dy = 10;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = 0;
            }
            if(event.type == SDL_KEYDOWN){
                if(event.key.keysym.sym == SDLK_UP)    y -= dy;
                if(event.key.keysym.sym == SDLK_DOWN)  y += dy;
                if(event.key.keysym.sym == SDLK_LEFT)  x -= dx;
                if(event.key.keysym.sym == SDLK_RIGHT) x += dx;
            }
        }

        // Clear screen (black)
        SDL_SetRenderDrawColor(screen.renderer, 0, 0, 0, 255);
        SDL_RenderClear(screen.renderer);

        // Draw the texture
        SDL_Rect dst = {x, y, 200, 150};
        SDL_RenderCopy(screen.renderer, screen.texture, NULL, &dst);

        // Present
        SDL_RenderPresent(screen.renderer);
    }
}

void Screen_setPixel(int x, int y, uint32_t color){
    if(!screen.on) return;
    Uint8 r = (color >> 24) & 0xFF;
    Uint8 g = (color >> 16) & 0xFF;
    Uint8 b = (color >> 8 ) & 0xFF;
    Uint8 a = (color >> 0 ) & 0xFF;
    SDL_Rect pixel = {.x = x, .y = y, .h = screen.scale, .w = screen.scale};
    SDL_SetRenderDrawColor(screen.renderer, r, g, b, a);
    SDL_RenderFillRect(screen.renderer, &pixel);
    SDL_SetRenderTarget(screen.renderer, NULL); // reset to window
}

void Screen_flush(void){
    if(!screen.on) return;
    SDL_RenderPresent(screen.renderer);
}

void Screen_end(void){
    SDL_DestroyTexture(screen.texture);
    SDL_DestroyRenderer(screen.renderer);
    SDL_DestroyWindow(screen.window);
    SDL_Quit();
    screen.on = 0;
}

// =====================================================================
// low level driver 
// from this point on NO use of SDL internals
// =====================================================================

#include "../inc/font.h"

#define WINDOW_SCALE    SCREEN_SCALE
#define GLYPH_HIGHT     8
#define GLYPH_LENGTH    sizeof(font[0])
#define WINDOW_HIGHT    SCREEN_HIGHT
#define WINDOW_LENGTH   SCREEN_LENGTH

uint32_t window_color = 0xFFFFFFFF;

int curser_x = 0;
int curser_y = 0;

// Render an 8x8 glyph to the screen
void _draw_glyph(int x, int y, const uint8_t glyph[8], uint32_t color) {
    if (!screen.on) return;

    for (int row = 0; row < 8; row++) {
        uint8_t row_bits = glyph[row];
        for (int col = 0; col < 8; col++) {
            if (row_bits & (1 << (7 - col))) { // MSB = leftmost pixel
                int pixel_x = x + col * WINDOW_SCALE;
                int pixel_y = y + row * WINDOW_SCALE;
                Screen_setPixel(pixel_x, pixel_y, color);
            }
        }
    }
    Screen_flush();
}


// entry to user output
void _putchar(char c){

    // printable ascii
    if( ' ' <= c && c <= '~'){
        _draw_glyph(curser_x, curser_y, font[c - ' '], window_color);
        curser_x += GLYPH_LENGTH*SCREEN_SCALE;
        if(curser_x >= WINDOW_LENGTH){
            curser_x = 0;
            curser_y += GLYPH_HIGHT*SCREEN_SCALE;
            if(curser_y >= WINDOW_HIGHT){
                curser_y = 0;
            }
        }
        return;
    }

    // ctrl chars
    switch (c) {

    case '\n':
        curser_x = 0;
        curser_y += GLYPH_HIGHT*SCREEN_SCALE;
        if(curser_y >= WINDOW_HIGHT){
            curser_y = 0;
        }
        break;
    
    case '\b':
        curser_x -= GLYPH_LENGTH*SCREEN_SCALE;
        if(curser_x <= 0){
            curser_x = 0;
            curser_y -= GLYPH_HIGHT*SCREEN_SCALE;
            if(curser_y <= 0){
                curser_y = 0;
            }
        }

    // more...
    
    default:
        break;
    }
}

// =====================================================================
// user library
// =====================================================================

#include <stdarg.h>

static void printint(long val, int base, int is_signed, int uppercase) {
    char tmp[32];
    int i = 0;
    unsigned long v;

    int negative = 0;

    if (is_signed && val < 0) {
        negative = 1;
        v = -val;
    } else {
        v = (unsigned long)val;
    }

    if (v == 0) {
        tmp[i++] = '0';
    } else {
        while (v) {
            int digit = v % base;
            tmp[i++] = (digit < 10)
                ? ('0' + digit)
                : ((uppercase ? 'A' : 'a') + digit - 10);
            v /= base;
        }
    }

    if (negative)
        tmp[i++] = '-';

    while (i--) {
        _putchar(tmp[i]);
    }
}


// core function
void _vprintf(const char* fmt, va_list args){

    int i = 0;
    int is_long = 0;
    char c, cc;
    const char* s = 0;

    while((c = fmt[i]) != '\0'){

        if(c == '%'){

            i++;                // move past '%'
            cc = fmt[i];

            if(cc == 'l'){
                is_long = 1;
                i++;
                cc = fmt[i];
            } else {
                is_long = 0;
            }

            switch (cc){

                case 'd':
                    if(is_long) printint(va_arg(args, long), 10, 1, 0);
                    else printint(va_arg(args, int), 10, 1, 0);
                    break;

                case 'u':
                    if(is_long) printint(va_arg(args, unsigned long), 10, 0, 0);
                    else printint((unsigned int)va_arg(args, int), 10, 0, 0);
                    break;
                
                case 'x':
                    if(is_long) printint(va_arg(args, unsigned long), 16, 0, 0);
                    else printint((unsigned int)va_arg(args, int), 16, 0, 0);
                    break;
                
                case 'X':
                    if(is_long) printint(va_arg(args, unsigned long), 16, 0, 1);
                    else printint((unsigned int)va_arg(args, int), 16, 0, 1);
                    break;
                    
                case 'b':
                    if(is_long) printint(va_arg(args, unsigned long), 2, 0, 0);
                    else printint((unsigned int)va_arg(args, int), 2, 0, 0);
                    break;

                case 'c':
                    _putchar(va_arg(args, int));
                    break;

                case 's':
                    s = va_arg(args, const char*);
                    if(!s) s = "(null)";
                    while(*s){
                        _putchar(*s++);
                    }
                    break;

                case '%':
                    _putchar('%');
                    break;

                default:
                    _putchar('%');
                    _putchar(cc);
                    break;
            }
        }
        else{
            _putchar(c);
        }

        i++;
    }
}

void _printf(const char* fmt, ...){
    va_list args;
    va_start(args, fmt);
    _vprintf(fmt, args);
    va_end(args);
}

// =====================================================================
// main
// =====================================================================

int main(void){

    Screen_init();

    _printf("name: %s, id: %d, lettr: %c, hash: 0x%X, test: %%, test: %r, b: 0x%b, long: %ld\n",
            "bob", 298746790, 'z', 0xCF45AA78, 0b1011001000110010, 18014398509481984);

    SDL_Event e;
    int runing = 1;
    while(runing){
        while(SDL_PollEvent(&e)){
            if(e.type == SDL_QUIT) runing = 0;
        }
    }

    Screen_end();

    return 0;
}