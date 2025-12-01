#include <SDL.h>
#include <SDL_ttf.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <util.h>

#define MAX_TEXT 4096

int main() {
  // 初始化 SDL 和 TTF
  SDL_Init(SDL_INIT_VIDEO);
  TTF_Init();

  SDL_Window *window =
      SDL_CreateWindow("SDL Terminal Emulator", SDL_WINDOWPOS_CENTERED,
                       SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_SHOWN);
  SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, 0);

  TTF_Font *font =
      TTF_OpenFont("/System/Library/Fonts/Supplemental/Arial.ttf", 20);
  if (!font) {
    printf("Failed to load font: %s\n", TTF_GetError());
    return 1;
  }

  // 建立 PTY 給 shell
  int master_fd;
  pid_t pid = forkpty(&master_fd, NULL, NULL, NULL);
  if (pid == 0) {
    execlp("/bin/bash", "bash", NULL);
    exit(1);
  }

  fcntl(master_fd, F_SETFL, O_NONBLOCK);

  char shell_output[MAX_TEXT] = "";
  char input_buffer[256] = "";
  int input_len = 0;

  printf("視窗顯示 Shell，輸入指令並按 Enter 執行。\n");

  SDL_Event e;
  int running = 1;

  while (running) {
    // Handle Events
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT)
        running = 0;

      if (e.type == SDL_TEXTINPUT) {
        strcat(input_buffer, e.text.text);
        input_len++;
      }

      if (e.type == SDL_KEYDOWN) {
        if (e.key.keysym.sym == SDLK_BACKSPACE && input_len > 0) {
          input_buffer[--input_len] = '\0';
        }
        if (e.key.keysym.sym == SDLK_RETURN) {
          write(master_fd, input_buffer, strlen(input_buffer));
          write(master_fd, "\n", 1);
          input_buffer[0] = '\0';
          input_len = 0;
        }
      }
    }

    // Read from shell
    char buffer[256];
    int n = read(master_fd, buffer, sizeof(buffer) - 1);
    if (n > 0) {
      buffer[n] = '\0';
      strcat(shell_output, buffer);
      if (strlen(shell_output) > MAX_TEXT - 256)
        memmove(shell_output, shell_output + 256, strlen(shell_output) - 255);
    }

    // Render
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    SDL_Color color = {0, 255, 0};
    SDL_Surface *textSurface =
        TTF_RenderText_Blended_Wrapped(font, shell_output, color, 780);
    SDL_Texture *textTexture =
        SDL_CreateTextureFromSurface(renderer, textSurface);
    SDL_Rect textRect = {10, 10, textSurface->w, textSurface->h};
    SDL_RenderCopy(renderer, textTexture, NULL, &textRect);

    SDL_RenderPresent(renderer);
    SDL_FreeSurface(textSurface);
    SDL_DestroyTexture(textTexture);

    SDL_Delay(16);
  }

  // Cleanup
  TTF_CloseFont(font);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(window);
  TTF_Quit();
  SDL_Quit();
  return 0;
}