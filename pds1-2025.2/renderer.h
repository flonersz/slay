#ifndef _RENDERER_H_
#define _RENDERER_H_

#include <allegro5/allegro5.h>
#include <allegro5/allegro_font.h>
#include "structs.h"

typedef struct {
  ALLEGRO_DISPLAY* display;
  ALLEGRO_BITMAP* display_buffer;
  ALLEGRO_FONT* font;
  
  // Ponteiro para o estado do jogo
  GameState* game;
  
  // Imagens do jogo
  ALLEGRO_BITMAP* bg_image;
  ALLEGRO_BITMAP* player_image;
  ALLEGRO_BITMAP* enemy_weak_image;
  ALLEGRO_BITMAP* enemy_strong_image;
  ALLEGRO_BITMAP* card_attack_image;
  ALLEGRO_BITMAP* card_defense_image;
  ALLEGRO_BITMAP* card_special_image;
} Renderer;

void FillRenderer(Renderer* renderer);

void Render(Renderer* renderer);

void ClearRenderer(Renderer* renderer);

#endif