#include <cstdint>
#include <iostream>
#include <cstdio>
#include <cstring>
#include <random>
#include "Chip8.h"

using namespace std;

    void Chip8::initialize() {

        //Enter the location of a .ch8 ROM file
        string filename = "";

        pc = 0x200;
        opcode = 0;
        I = 0;
        sp = 0;

        memset(gfx, 0, sizeof(gfx));
        memset(stack, 0, sizeof(stack));
        memset(V, 0, sizeof(V));
        memset(memory, 0, sizeof(memory));

        //load fontset
        for (int i = 0; i < 80; i++) {
            memory[i+0x50] = chip8_fontset[i];
        }

        soundTimer = 0;
        delayTimer = 0;

        // Read in rom file to memory
        FILE* file = fopen(filename.c_str(), "rb");
        if (!file) {
            cerr << "Could not read file" << endl;
            return;
        }
        fseek(file, 0, SEEK_END);
        const size_t filesize = ftell(file);
        rewind(file);
        if (filesize > sizeof(memory) - 0x200) {
            cerr << "File too large" << endl;
            return;
        }
        fread(&memory[0x200], 1, filesize, file);
        fclose(file);

        // After fread and fclose in initialize(), add:
        printf("Loaded ROM: %s\n", filename.c_str());
        printf("Filesize: %zu bytes\n", filesize);

        // Print first 64 bytes as hex and ASCII
        printf("First 64 bytes at 0x200:\n");
        for (size_t i = 0; i < 64 && i < filesize; ++i) {
            unsigned char b = memory[0x200 + i];
            printf("%02X ", b);
            if ((i + 1) % 16 == 0) printf("  ");
        }
        printf("\nASCII view:\n");
        for (size_t i = 0; i < 64 && i < filesize; ++i) {
            unsigned char b = memory[0x200 + i];
            putchar(isprint(b) ? b : '.');
            if ((i + 1) % 64 == 0) printf("\n");
        }
        printf("\n");

    }

    void Chip8::emulateCycle() {
        //fetch opcode
        if (pc >= 0x1000 - 1) {
            cerr << "PC out of bounds: " << hex << pc << dec << endl;
            return;
        }
        opcode = memory[pc] << 8 | memory[pc + 1];
        //cout << hex << opcode << dec << endl;
        //decode
        switch (opcode & 0xF000) {
            case 0x0000:
                switch(opcode & 0x000F) {
                    case 0x0000:
                        //Clear the display
                        for (int i = 0; i < 2048; ++i) {
                            gfx[i] = 0;
                        }
                        pc+=2;
                        drawFlag = true;
                        break;
                    case 0x000E:
                        //return from subroutine
                        --sp;
                        pc = stack[sp];
                        pc += 2;
                        break;
                    default:
                        printf ("Unknown opcode [0x0000]: 0x%X\n", opcode);
                }
                break;
            case 0x1000: {
                pc = opcode & 0x0FFF;
                break;
            }
            case 0x2000: {
                stack[sp] = pc;
                ++sp;
                pc = opcode & 0x0FFF;
                break;
            }
            case 0x3000: {
                //3xkk: skip instruction if Vx = kk
                uint16_t x = (opcode & 0x0F00) >> 8;
                uint16_t kk = opcode & 0x00FF;
                if (V[x] == kk) {
                    pc+=4;
                } else {
                    pc += 2;
                }
                break;
            }
            case 0x4000: {
                //4xkk: skip next instruction if Vx != kk
                uint16_t x = (opcode & 0x0F00) >> 8;
                uint16_t kk = opcode & 0x00FF;
                if (V[x] != kk) {
                    pc+=4;
                } else {
                    pc += 2;
                }
                break;
            }
            case 0x5000: {
                //5xy0: skip next instruction if Vx = Vy
                uint16_t x = (opcode & 0x0F00) >> 8;
                uint16_t y = (opcode & 0x00F0) >> 4;
                if (V[x] == V[y]) {
                    pc+=4;
                } else {
                    pc+=2;
                }
                break;
            }
            case 0x6000: {
                //6xkk: puts the value kk into register Vx
                uint16_t x = (opcode & 0x0F00) >> 8;
                V[x] = opcode & 0x00FF;
                pc+=2;
                break;
            }
            case 0x7000: {
                //7xkk: add Vx, byte
                uint16_t x = (opcode & 0x0F00) >> 8;
                uint16_t kk = (opcode & 0x00FF);
                V[x] = V[x] + kk;
                pc+=2;
                break;
            }
            case 0x8000: {
                uint16_t x = (opcode & 0x0F00) >> 8;
                uint16_t y = (opcode & 0x00F0) >> 4;
                switch (opcode & 0x000F) {
                    case 0x0000: {
                        //8xy0: set Vx = Vy
                        V[x] = V[y];
                        pc+=2;
                        break;
                    }
                    case 0x0001: {
                        //8xy1: set Vx = Vx OR Vy
                        V[x] = V[x] | V[y];
                        pc+=2;
                        break;
                    }
                    case 0x0002: {
                        //8xy2: set Vx = Vx AND Vy
                        V[x] = V[x] & V[y];
                        pc+=2;
                        break;
                    }
                    case 0x0003: {
                        //8xy3: set Vx = Vx XOR Vy
                        V[x] = V[x] ^ V[y];
                        pc+=2;
                        break;
                    }
                    case 0x0004: {
                        //8xy4: set Vx = Vx + Vy, set VF = carry
                        V[(opcode & 0x0F00) >> 8] += V[(opcode & 0x00F0) >> 4];
                        if(V[(opcode & 0x00F0) >> 4] > (0xFF - V[(opcode & 0x0F00) >> 8]))
                            V[0xF] = 1; //carry
                        else
                            V[0xF] = 0;
                        pc += 2;
                        break;
                    }
                    case 0x0005: {
                        //set Vx = Vx - Vy, set VF = NOT borrow
                        if (V[x] > V[y]) {
                            V[15] = 1;
                        } else {
                            V[15] = 0;
                        }
                        V[x] = V[x] - V[y];
                        pc+=2;
                        break;
                    }
                    case 0x0006: {
                        //8xy6: set Vx SHR 1
                        V[0xF] = V[x] & 0x1;
                        V[x] >>= 1;
                        pc += 2;
                        break;
                    }
                    case 0x0007: {
                        //8xy7: SUBN Vx, Vy
                        if (V[y] > V[x]) {
                            V[15] = 1;
                        } else {
                            V[15] = 0;
                        }
                        V[x] = V[y] - V[x];
                        pc+=2;
                        break;
                    }
                    case 0x000E: {
                        //8xyE: set Vx = Vx SHL 1
                        // set VF to the MSB prior to shift
                        V[0xF] = (V[x] & 0x80) ? 1 : 0;
                        V[x] = (V[x] << 1) & 0xFF;  // keep it 8-bit
                        pc += 2;
                        break;
                    }
                    default: {
                        printf ("Unknown opcode [0x8000]: 0x%X\n", opcode);
                        pc+=2;
                        break;
                    }
                }
                break;
            }
            case 0x9000: {
                //9xy0: skip next instruction if Vx != Vy
                uint16_t x = (opcode & 0x0F00) >> 8;
                uint16_t y = (opcode & 0x00F0) >> 4;
                if (V[x] != V[y]) {
                    pc += 4;
                } else {
                    pc+=2;
                }
                break;
            }
            case 0xA000: {
                I = opcode & 0xFFF;
                pc += 2;
                break;
            }
            case 0xB000: {
                //Bnnn: jump to location nnn + V0
                uint16_t nnn = opcode & 0x0FFF;
                pc = nnn + V[0];
                break;
            }
            case 0xC000: {
                //Cxkk: set Vx = random byte AND kk
                random_device rd;
                mt19937 gen(rd());
                uniform_int_distribution<> dis(0, 255);
                int random = dis(gen);
                uint16_t x = (opcode & 0x0F00) >> 8;
                uint16_t kk = (opcode & 0x00FF);
                V[x] = random & kk;
                pc+=2;
                break;
            }
            case 0xD000: {
                //Dxyn: Display n-byte sprite starting at memory location I at (Vx, Vy), set VF = collision
                uint16_t vx = V[(opcode & 0x0F00) >> 8];
                uint16_t vy = V[(opcode & 0x00F0) >> 4];
                uint16_t n = opcode & 0x000F;

                V[0xF] = 0;
                for (int yline = 0; yline < n; ++yline) {
                    uint8_t pixel = memory[I + yline];
                    for (int xline = 0; xline < 8; ++xline) {
                        if ((pixel & (0x80 >> xline)) != 0) {
                            uint16_t xcoord = (vx + xline) % 64;
                            uint16_t ycoord = (vy + yline) % 32;
                            uint16_t index = xcoord + (ycoord * 64);
                            if (gfx[index] == 1)
                                V[0xF] = 1;
                            gfx[index] ^= 1;
                        }
                    }
                }
                pc += 2;
                drawFlag = true;
                break;
            }
            case 0xE000: {
                switch (opcode & 0x00FF) {
                    case 0x009E: {
                        //Ex9E: Skip next instruction if key with the value of Vx is pressed
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        if (key[V[x]] != 0) {
                            pc+=4;
                        } else {
                            pc+=2;
                        }
                        break;
                    }
                    case 0x00A1: {
                        //Ex9E: Skip next instruction if key with the value of Vx isn't pressed
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        if (key[V[x]] == 0) {
                            pc+=4;
                        } else {
                            pc+=2;
                        }
                        break;
                    }
                    default: {
                        printf ("Unknown opcode [0x8000]: 0x%X\n", opcode);
                        pc+=2;
                        break;
                    }
                }
                break;
            }
            case 0xF000: {
                switch (opcode & 0x00FF) {
                    case 0x0007: {
                        //Fx07: set Vx = delay timer
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        V[x] = delayTimer;
                        pc+=2;
                        break;
                    }
                    case 0x000A: {
                        //Fx0A: wait for a key press, store the value of the key in Vx
                        bool pressed = false;
                        for (int i = 0; i < 16; ++i) {
                            if (key[i] != 0) {
                                pressed = true;
                                uint16_t x = (opcode & 0x0F00) >> 8;
                                V[x] = i;
                            }
                        }
                        if (!pressed)
                            return;
                        pc+=2;
                        break;
                    }
                    case 0x0015: {
                        //Fx15: set delay timer = Vx
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        delayTimer = V[x];
                        pc+=2;
                        break;
                    }
                    case 0x0018: {
                        //Fx18: set sound timer = Vx
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        soundTimer = V[x];
                        pc+=2;
                        break;
                    }
                    case 0x001E: {
                        //fx1E: set I = I + Vx
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        I = I + V[x];
                        pc+=2;
                        break;
                    }
                    case 0x0029: {
                        //Fx29: set I = location of sprite for digit Vx
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        I = V[x] * 5;
                        pc+=2;
                        break;
                    }
                    case 0x0033: {
                        //Fx33: store BCD representation of Vx in memory locations I, I+1, I+2
                        memory[I] = V[(opcode & 0x0F00) >> 8] / 100;
                        memory[I + 1] = (V[(opcode & 0x0F00) >> 8] / 10) % 10;
                        memory[I + 2] = V[(opcode & 0x0F00) >> 8] % 10;
                        pc += 2;
                        break;
                    }
                    case 0x0055: {
                        //Fx55: store registers V0 through Vx in memory starting at location I
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        for (int i = 0; i <= x; i++) {
                            memory[I + i] = V[i];
                        }
                        I += x + 1;
                        pc+=2;
                        break;
                    }
                        case 0x0065: {
                        //Fx65: read registers V0 through Vx from memory starting at location I
                        uint16_t x = (opcode & 0x0F00) >> 8;
                        for (int i = 0; i <= x; i++) {
                            V[i] = memory[I + i];
                        }
                        pc+=2;
                        break;
                    }
                    default: {
                        printf ("Unknown opcode [0x8000]: 0x%X\n", opcode);
                    }
                }
                break;
            }
            default:
                cerr << "Unkown opcode " << opcode << endl;
                pc+=2;
                break;
        }

        //Update timers
        if (delayTimer > 0)
            --delayTimer;
        if (soundTimer > 0) {
            if (soundTimer == 1) {
                cout << "BEEP" << endl;
            }
            --soundTimer;
        }

    }
