#include <chrono>
#include <iostream>

#include "Chip8.h"
#include <SDL.h>
#include <thread>

int width = 1024;
int height = 512;

using namespace std;

uint16_t keymap[16] = {
    SDLK_x,
    SDLK_1,
    SDLK_2,
    SDLK_3,
    SDLK_q,
    SDLK_w,
    SDLK_e,
    SDLK_a,
    SDLK_s,
    SDLK_d,
    SDLK_z,
    SDLK_c,
    SDLK_4,
    SDLK_r,
    SDLK_f,
    SDLK_v,
};


int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_EVERYTHING);
    SDL_Window* window = SDL_CreateWindow("Chip8", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, SDL_WINDOW_OPENGL);
    if (window == NULL) {
        cerr << "Error creating window";
        return 1;

    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (renderer == NULL) {
        cerr << "Error creating renderer";
        return 1;

    }

    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 64, 32);

    Chip8 cpu = Chip8();
    cpu.initialize();
    uint32_t pixels[2048];

    while (true) {
        cpu.emulateCycle();
        SDL_Event e;
        if (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                return 0;

            }

        }
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_ESCAPE)
                break;

            for (int i = 0; i < 16; ++i) {
                if (e.key.keysym.sym == keymap[i]) {
                    cpu.key[i] = 1;

                }
            }

        }

        if (e.type == SDL_KEYUP) {
            for (int i = 0; i < 16; ++i) {
                if (e.key.keysym.sym == keymap[i]) {
                    cpu.key[i] = 0;

                }

            }

        }
        if (cpu.drawFlag) {
            cpu.drawFlag = false;
            for (int i = 0; i < 2048; ++i) {
                uint8_t pixel = cpu.gfx[i];
                pixels[i] = (0x00FFFFFF * pixel) | 0xFF000000;

            }
            SDL_UpdateTexture(texture, NULL, pixels, 64 * sizeof(Uint32));
            SDL_RenderClear(renderer);
            SDL_RenderCopy(renderer, texture, NULL, NULL);
            SDL_RenderPresent(renderer);

        }
        std::this_thread::sleep_for(std::chrono::microseconds(1200));

    }
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;

}