#include "renderer.h"

#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "constants.h"
#include "utils.h"
#include "structs.h"

void DrawScaledText(ALLEGRO_FONT* font, ALLEGRO_COLOR color, float x, float y,
                    float xscale, float yscale, int alignment,
                    const char* text) {
  ALLEGRO_TRANSFORM transform;
  al_identity_transform(&transform);
  al_scale_transform(&transform, xscale, yscale);
  al_use_transform(&transform);

  al_draw_text(font, color, x, y, alignment, text);
  
  al_identity_transform(&transform);
  al_use_transform(&transform);
}

void DrawCenteredScaledText(ALLEGRO_FONT* font, ALLEGRO_COLOR color, float x,
                            float y, float xscale, float yscale, char* text) {
  DrawScaledText(font, color, x, y, xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
}

void FillRenderer(Renderer* renderer) {
  al_set_new_display_option(ALLEGRO_SAMPLE_BUFFERS, 1, ALLEGRO_SUGGEST);
  al_set_new_display_option(ALLEGRO_SAMPLES, 8, ALLEGRO_SUGGEST);
  al_set_new_bitmap_flags(ALLEGRO_MIN_LINEAR | ALLEGRO_MAG_LINEAR);

  renderer->display = al_create_display(DISPLAY_WIDTH, DISPLAY_HEIGHT);
  must_init(renderer->display, "display");

  renderer->display_buffer =
      al_create_bitmap(DISPLAY_BUFFER_WIDTH, DISPLAY_BUFFER_HEIGHT);
  must_init(renderer->display_buffer, "display buffer");

  renderer->font = al_create_builtin_font();
  must_init(renderer->font, "font");
  
  renderer->game = NULL;
  
  // Carrega as imagens (se existirem)
  printf("Tentando carregar imagens...\n");
  
  renderer->bg_image = al_load_bitmap("assets/background.png");
  if (renderer->bg_image) {
    printf("✓ Background carregado!\n");
  } else {
    printf("✗ Background não encontrado (assets/background.png)\n");
  }
  
  renderer->player_image = al_load_bitmap("assets/player.png");
  if (renderer->player_image) {
    printf("✓ Player carregado!\n");
  } else {
    printf("✗ Player não encontrado (assets/player.png)\n");
  }
  
  renderer->enemy_weak_image = al_load_bitmap("assets/enemy_weak.png");
  if (renderer->enemy_weak_image) {
    printf("✓ Enemy weak carregado!\n");
  } else {
    printf("✗ Enemy weak não encontrado (assets/enemy_weak.png)\n");
  }
  
  renderer->enemy_strong_image = al_load_bitmap("assets/enemy_strong.png");
  if (renderer->enemy_strong_image) {
    printf("✓ Enemy strong carregado!\n");
  } else {
    printf("✗ Enemy strong não encontrado (assets/enemy_strong.png)\n");
  }
  
  renderer->card_attack_image = al_load_bitmap("assets/card_attack.png");
  renderer->card_defense_image = al_load_bitmap("assets/card_defense.png");
  renderer->card_special_image = al_load_bitmap("assets/card_special.png");
  
  printf("Imagens carregadas!\n\n");
}

void RenderBackground(Renderer* renderer) {
  if (renderer->bg_image != NULL) {
    // Se tem imagem, desenha ela esticada na tela
    al_draw_scaled_bitmap(renderer->bg_image, 
                         0, 0, 
                         al_get_bitmap_width(renderer->bg_image),
                         al_get_bitmap_height(renderer->bg_image),
                         0, 0,
                         DISPLAY_BUFFER_WIDTH, DISPLAY_BUFFER_HEIGHT,
                         0);
  } else {
    // Fallback: cor sólida
    al_clear_to_color(al_map_rgb(20, 20, 40));
  }
}

void RenderDeck(Renderer* renderer, int x_left, int y_top, int num_cards) {
  ALLEGRO_BITMAP* prev_bmp_target = al_get_target_bitmap();

  ALLEGRO_BITMAP* deck_bitmap = al_create_bitmap(DECK_WIDTH, DECK_HEIGHT);
  al_set_target_bitmap(deck_bitmap);

  al_draw_filled_rounded_rectangle(0, 0, DECK_WIDTH, DECK_HEIGHT, 10, 10,
                                   al_map_rgb(100, 100, 150));
  al_draw_rounded_rectangle(0, 0, DECK_WIDTH, DECK_HEIGHT, 10, 10,
                           al_map_rgb(255, 255, 255), 2);
  
  // Desenha número de cartas
  char text[20];
  sprintf(text, "%d", num_cards);
  float xscale = 3.0, yscale = 3.0;
  DrawScaledText(renderer->font, al_map_rgb(255, 255, 255), 
                 (DECK_WIDTH * 0.5) / xscale, (DECK_HEIGHT * 0.5) / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
  
  al_set_target_bitmap(prev_bmp_target);

  al_draw_scaled_bitmap(deck_bitmap, 0, 0, DECK_WIDTH, DECK_HEIGHT, x_left,
                        y_top, DECK_WIDTH, DECK_HEIGHT, 0);
  al_destroy_bitmap(deck_bitmap);
}

void RenderHealthBar(float x_begin, float x_end, float y_down_left,
                     int current_hp, int max_hp, int shield,
                     ALLEGRO_FONT* font) {
  float mid_y = y_down_left - (HEALTH_BAR_HEIGHT * 0.5);
  
  // Fundo branco
  al_draw_filled_rounded_rectangle(
      x_begin - HEALTH_BAR_BACKGROUND_EXTRA,
      y_down_left - HEALTH_BAR_BACKGROUND_EXTRA,
      x_end + HEALTH_BAR_BACKGROUND_EXTRA,
      y_down_left - HEALTH_BAR_HEIGHT + HEALTH_BAR_BACKGROUND_EXTRA,
      HEALTH_BAR_RX, HEALTH_BAR_RY, al_map_rgb(255, 255, 255));
  
  // Barra de vida (proporcional)
  float health_ratio = (float)current_hp / max_hp;
  float health_width = (x_end - x_begin) * health_ratio;
  
  ALLEGRO_COLOR health_color;
  if (health_ratio > 0.5) {
    health_color = al_map_rgb(50, 200, 50);  // Verde
  } else if (health_ratio > 0.25) {
    health_color = al_map_rgb(255, 200, 0);  // Amarelo
  } else {
    health_color = al_map_rgb(200, 50, 50);  // Vermelho
  }
  
  al_draw_filled_rounded_rectangle(
      x_begin, y_down_left - HEALTH_BAR_HEIGHT,
      x_begin + health_width, y_down_left,
      HEALTH_BAR_RX, HEALTH_BAR_RY, health_color);
  
  // Texto da vida
  char text[100];
  sprintf(text, "%d/%d", current_hp, max_hp);
  float x_scale = 1.5, y_scale = 1.5;
  DrawScaledText(font, al_map_rgb(0, 0, 0), (x_begin + x_end) / 2.0 / x_scale,
                 mid_y / y_scale, x_scale, y_scale, ALLEGRO_ALIGN_CENTRE, text);
  
  // Mostra escudo se houver
  if (shield > 0) {
    sprintf(text, "[%d]", shield);
    DrawScaledText(font, al_map_rgb(100, 150, 255), 
                   (x_begin + x_end) / 2.0 / x_scale,
                   (y_down_left + 15) / y_scale, x_scale, y_scale, 
                   ALLEGRO_ALIGN_CENTRE, text);
  }
}

void RenderEnemyIntent(float x_center, float y_top, EnemyAction action, 
                       ALLEGRO_FONT* font) {
  char text[50];
  ALLEGRO_COLOR color;
  
  if (action.type == ACTION_ATTACK) {
    sprintf(text, "ATK:%d", action.value);
    color = al_map_rgb(255, 100, 100);
  } else {
    sprintf(text, "DEF:%d", action.value);
    color = al_map_rgb(100, 150, 255);
  }
  
  float xscale = 2.0, yscale = 2.0;
  DrawScaledText(font, color, x_center / xscale, y_top / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
}

void RenderCreature(const Renderer* renderer, int begin_x, int mid_y,
                    int width, int current_hp, int max_hp, int shield,
                    bool is_enemy, EnemyType enemy_type, 
                    EnemyAction* next_action, bool is_selected) {
  // Escolhe a imagem apropriada
  ALLEGRO_BITMAP* image = NULL;
  ALLEGRO_COLOR fallback_color;
  
  if (is_enemy) {
    if (enemy_type == ENEMY_STRONG && renderer->enemy_strong_image != NULL) {
      image = renderer->enemy_strong_image;
    } else if (enemy_type == ENEMY_WEAK && renderer->enemy_weak_image != NULL) {
      image = renderer->enemy_weak_image;
    }
    
    // Cor fallback
    fallback_color = (enemy_type == ENEMY_STRONG) ? 
                     al_map_rgb(150, 50, 50) : al_map_rgb(100, 100, 100);
  } else {
    if (renderer->player_image != NULL) {
      image = renderer->player_image;
    }
    fallback_color = al_map_rgb(100, 200, 100);
  }
  
  // Borda de seleção
  if (is_selected) {
    al_draw_filled_circle(begin_x + width / 2.0, mid_y, width + 5,
                          al_map_rgb(255, 255, 0));
  }
  
  // Desenha a imagem ou círculo
  if (image != NULL) {
    // Desenha imagem centrada e escalada
    int img_w = al_get_bitmap_width(image);
    int img_h = al_get_bitmap_height(image);
    float scale = (width * 2.0) / img_w;
    int scaled_h = img_h * scale;
    
    al_draw_scaled_bitmap(image,
                         0, 0, img_w, img_h,
                         begin_x, mid_y - scaled_h/2,
                         width * 2, scaled_h,
                         0);
  } else {
    // Fallback: círculo colorido
    al_draw_filled_circle(begin_x + width / 2.0, mid_y, width, fallback_color);
    al_draw_circle(begin_x + width / 2.0, mid_y, width, al_map_rgb(255, 255, 255), 3);
  }
  
  float x_end = begin_x + width;

  // Barra de vida
  float health_bar_y = mid_y + width + 20;
  RenderHealthBar(begin_x, x_end, health_bar_y, current_hp, max_hp, shield, 
                  renderer->font);

  // Mostra próxima ação do inimigo
  if (is_enemy && next_action != NULL) {
    RenderEnemyIntent(begin_x + width / 2.0, mid_y - width - 30, 
                      *next_action, renderer->font);
  }
}

void RenderCard(const Renderer* renderer, int x_left, int y_top, 
                Card card, bool is_selected) {
  ALLEGRO_BITMAP* prev_target = al_get_target_bitmap();
  ALLEGRO_BITMAP* card_bitmap = al_create_bitmap(CARD_WIDTH, CARD_HEIGHT);
  al_set_target_bitmap(card_bitmap);

  // Escolhe imagem de fundo da carta
  ALLEGRO_BITMAP* card_bg = NULL;
  ALLEGRO_COLOR bg_color;
  ALLEGRO_COLOR border_color;
  
  switch (card.type) {
    case CARD_ATTACK:
      card_bg = renderer->card_attack_image;
      bg_color = al_map_rgb(200, 100, 100);
      border_color = al_map_rgb(255, 50, 50);
      break;
    case CARD_DEFENSE:
      card_bg = renderer->card_defense_image;
      bg_color = al_map_rgb(100, 150, 200);
      border_color = al_map_rgb(50, 100, 255);
      break;
    case CARD_SPECIAL:
      card_bg = renderer->card_special_image;
      bg_color = al_map_rgb(150, 100, 200);
      border_color = al_map_rgb(200, 50, 255);
      break;
  }
  
  // Desenha imagem ou cor de fundo
  if (card_bg != NULL) {
    al_draw_scaled_bitmap(card_bg, 0, 0,
                         al_get_bitmap_width(card_bg),
                         al_get_bitmap_height(card_bg),
                         0, 0, CARD_WIDTH, CARD_HEIGHT, 0);
  } else {
    al_draw_filled_rounded_rectangle(0, 0, CARD_WIDTH, CARD_HEIGHT, 10, 10, bg_color);
  }
  
  float border_width = is_selected ? 4 : 2;
  ALLEGRO_COLOR final_border = is_selected ? al_map_rgb(255, 255, 0) : border_color;
  al_draw_rounded_rectangle(0, 0, CARD_WIDTH, CARD_HEIGHT, 10, 10,
                            final_border, border_width);

  // Tipo da carta (topo)
  char type_text[20];
  switch (card.type) {
    case CARD_ATTACK: sprintf(type_text, "ATAQUE"); break;
    case CARD_DEFENSE: sprintf(type_text, "DEFESA"); break;
    case CARD_SPECIAL: sprintf(type_text, "ESPECIAL"); break;
  }
  
  float xscale = 2.0, yscale = 2.0;
  DrawScaledText(renderer->font, al_map_rgb(255, 255, 255), 
                 (CARD_WIDTH * 0.5) / xscale, (CARD_HEIGHT * 0.15) / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, type_text);

  // Efeito (centro) - só para cartas não especiais
  if (card.type != CARD_SPECIAL) {
    char effect_text[20];
    sprintf(effect_text, "%d", card.effect);
    xscale = 5.0; yscale = 5.0;
    DrawScaledText(renderer->font, al_map_rgb(255, 255, 255),
                   (CARD_WIDTH * 0.5) / xscale, (CARD_HEIGHT * 0.45) / yscale,
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, effect_text);
  } else {
    // Carta especial - texto diferente
    xscale = 2.0; yscale = 2.0;
    DrawScaledText(renderer->font, al_map_rgb(255, 255, 255),
                   (CARD_WIDTH * 0.5) / xscale, (CARD_HEIGHT * 0.45) / yscale,
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, "NOVA MAO");
  }

  // Custo (inferior)
  char cost_text[20];
  sprintf(cost_text, "CUSTO: %d", card.cost);
  xscale = 2.0; yscale = 2.0;
  DrawScaledText(renderer->font, al_map_rgb(255, 255, 255),
                 (CARD_WIDTH * 0.5) / xscale, (CARD_HEIGHT * 0.8) / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, cost_text);

  al_set_target_bitmap(prev_target);
  
  // Offset vertical se selecionado
  int y_offset = is_selected ? -20 : 0;
  
  al_draw_scaled_bitmap(card_bitmap, 0, 0, CARD_WIDTH, CARD_HEIGHT, 
                        x_left, y_top + y_offset, CARD_WIDTH, CARD_HEIGHT, 0);

  al_destroy_bitmap(card_bitmap);
}

void RenderPlayerHand(Renderer* renderer) {
  if (renderer->game == NULL || renderer->game->current_combat == NULL) {
    return;
  }
  
  Combat* combat = renderer->game->current_combat;
  Player* player = combat->player;
  
  int num_cards = player->hand.size;
  if (num_cards == 0) return;
  
  // Calcula espaçamento entre cartas
  int spacing = 20;
  int total_width = (CARD_WIDTH * num_cards) + (spacing * (num_cards - 1));
  int start_x = (DISPLAY_BUFFER_WIDTH - total_width) / 2;
  
  // Desenha cada carta
  for (int i = 0; i < num_cards; i++) {
    int x = start_x + i * (CARD_WIDTH + spacing);
    int y = HAND_BEGIN_Y;
    bool is_selected = (i == combat->selected_card);
    
    // Animação de carta sendo jogada
    if (renderer->game->animations.card_animation_index == i) {
      int timer = renderer->game->animations.card_animation_timer;
      // Carta sobe durante a animação
      y -= (20 - timer) * 3;
    }
    
    RenderCard(renderer, x, y, player->hand.cards[i], is_selected);
  }
}

void RenderEnemies(Renderer* renderer) {
  if (renderer->game == NULL || renderer->game->current_combat == NULL) {
    return;
  }
  
  Combat* combat = renderer->game->current_combat;
  
  // Posições dos inimigos na tela
  int enemy_y = PLAYER_BEGIN_Y + PLAYER_RADIUS;
  int enemy_radius = 80;
  int enemy1_x = 1200;
  int enemy2_x = 1500;
  
  for (int i = 0; i < combat->num_enemies; i++) {
    Enemy* enemy = &combat->enemies[i];
    
    if (!enemy->is_alive) continue;
    
    int x = (i == 0) ? enemy1_x : enemy2_x;
    bool is_selected = (i == combat->selected_enemy);
    
    EnemyAction next_action = enemy->actions[enemy->current_action_index];
    
    RenderCreature(renderer, x, enemy_y, enemy_radius,
                   enemy->hp, enemy->max_hp, enemy->shield,
                   true, enemy->type, &next_action, is_selected);
  }
}

void RenderEnergy(Renderer* renderer) {
  if (renderer->game == NULL || renderer->game->current_combat == NULL) {
    return;
  }
  
  Player* player = renderer->game->current_combat->player;
  
  // Desenha círculos de energia
  int energy_x = 150;
  int energy_y = 850;
  int energy_radius = 30;
  int energy_spacing = 70;
  
  for (int i = 0; i < 3; i++) {
    ALLEGRO_COLOR color = (i < player->energy) ? 
                          al_map_rgb(100, 200, 255) : 
                          al_map_rgb(50, 50, 50);
    
    al_draw_filled_circle(energy_x + i * energy_spacing, energy_y, 
                          energy_radius, color);
    al_draw_circle(energy_x + i * energy_spacing, energy_y, 
                   energy_radius, al_map_rgb(255, 255, 255), 2);
  }
  
  // Texto
  char text[20];
  sprintf(text, "ENERGIA: %d/3", player->energy);
  float xscale = 2.0, yscale = 2.0;
  DrawScaledText(renderer->font, al_map_rgb(255, 255, 255),
                 energy_x / xscale, (energy_y - 50) / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_LEFT, text);
}

void RenderGameInfo(Renderer* renderer) {
  if (renderer->game == NULL) return;
  
  GameState* game = renderer->game;
  
  if (game->state == STATE_COMBAT) {
    // Info do combate
    char text[100];
    sprintf(text, "COMBATE: %d/10", game->combats_won + 1);
    float xscale = 3.0, yscale = 3.0;
    DrawScaledText(renderer->font, al_map_rgb(255, 255, 255),
                   (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 30 / yscale,
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
  }
  
  // Game Over / Vitória
  if (game->state == STATE_GAME_OVER) {
    char text[100];
    sprintf(text, "GAME OVER");
    float xscale = 5.0, yscale = 5.0;
    DrawScaledText(renderer->font, al_map_rgb(255, 100, 100),
                   (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 
                   (DISPLAY_BUFFER_HEIGHT * 0.4) / yscale,
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
    
    xscale = 2.0; yscale = 2.0;
    sprintf(text, "Pressione Q para sair");
    DrawScaledText(renderer->font, al_map_rgb(200, 200, 200),
                   (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 
                   (DISPLAY_BUFFER_HEIGHT * 0.6) / yscale,
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
  } else if (game->state == STATE_VICTORY) {
    char text[100];
    sprintf(text, "VITORIA!");
    float xscale = 5.0, yscale = 5.0;
    DrawScaledText(renderer->font, al_map_rgb(100, 255, 100),
                   (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 
                   (DISPLAY_BUFFER_HEIGHT * 0.4) / yscale,
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
    
    xscale = 2.0; yscale = 2.0;
    sprintf(text, "Pressione Q para sair");
    DrawScaledText(renderer->font, al_map_rgb(200, 200, 200),
                   (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 
                   (DISPLAY_BUFFER_HEIGHT * 0.6) / yscale,
                   xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
  }
}

void RenderMenu(Renderer* renderer) {
  if (renderer->game == NULL) return;
  
  GameState* game = renderer->game;
  
  // Título
  char text[100];
  sprintf(text, "SLAY THE SPIRE");
  float xscale = 6.0, yscale = 6.0;
  DrawScaledText(renderer->font, al_map_rgb(255, 200, 100),
                 (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 200 / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
  
  // Opção PLAY
  xscale = 4.0; yscale = 4.0;
  ALLEGRO_COLOR play_color = (game->menu_selected == 0) ? 
                              al_map_rgb(255, 255, 0) : 
                              al_map_rgb(200, 200, 200);
  sprintf(text, "> PLAY");
  DrawScaledText(renderer->font, play_color,
                 (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 450 / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
  
  // Opção QUIT
  ALLEGRO_COLOR quit_color = (game->menu_selected == 1) ? 
                              al_map_rgb(255, 255, 0) : 
                              al_map_rgb(200, 200, 200);
  sprintf(text, "> QUIT");
  DrawScaledText(renderer->font, quit_color,
                 (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 550 / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
  
  // Instruções
  xscale = 2.0; yscale = 2.0;
  sprintf(text, "Use SETAS para navegar, ENTER para confirmar");
  DrawScaledText(renderer->font, al_map_rgb(150, 150, 150),
                 (DISPLAY_BUFFER_WIDTH * 0.5) / xscale, 750 / yscale,
                 xscale, yscale, ALLEGRO_ALIGN_CENTRE, text);
}

void RenderAnimations(Renderer* renderer) {
  if (renderer->game == NULL) return;
  
  AnimationSystem* anim = &renderer->game->animations;
  
  // Renderiza textos flutuantes
  for (int i = 0; i < 10; i++) {
    if (anim->floating_texts[i].active) {
      float xscale = 4.0, yscale = 4.0;
      DrawScaledText(renderer->font, anim->floating_texts[i].color,
                     anim->floating_texts[i].x / xscale,
                     anim->floating_texts[i].y / yscale,
                     xscale, yscale, ALLEGRO_ALIGN_CENTRE,
                     anim->floating_texts[i].text);
    }
  }
}

void Render(Renderer* renderer) {
  // Screen shake offset
  int shake_x = 0, shake_y = 0;
  if (renderer->game != NULL && renderer->game->animations.screen_shake.active) {
    int intensity = renderer->game->animations.screen_shake.intensity;
    shake_x = (rand() % (intensity * 2)) - intensity;
    shake_y = (rand() % (intensity * 2)) - intensity;
  }
  
  al_set_target_bitmap(renderer->display_buffer);
  RenderBackground(renderer);
  
  if (renderer->game != NULL) {
    // DEBUG: Mostra qual estado está
    printf("Estado atual: %d (0=MENU, 1=COMBAT, 2=GAME_OVER, 3=VICTORY)\n", renderer->game->state);
    
    if (renderer->game->state == STATE_MENU) {
      // Renderiza menu
      RenderMenu(renderer);
    } else if (renderer->game->state == STATE_COMBAT && 
               renderer->game->current_combat != NULL) {
      // Renderiza combate
      Combat* combat = renderer->game->current_combat;
      Player* player = combat->player;
      
      // Renderiza pilhas
      RenderDeck(renderer, DRAW_DECK_X + shake_x, DRAW_DECK_Y + shake_y, 
                 player->draw_pile.size);
      RenderDeck(renderer, DRAW_DECK_X + 100 + shake_x, DRAW_DECK_Y + shake_y, 
                 player->discard_pile.size);
      
      // Renderiza jogador
      RenderCreature(renderer, PLAYER_BEGIN_X + shake_x, 
                     PLAYER_BEGIN_Y + PLAYER_RADIUS + shake_y,
                     PLAYER_RADIUS, player->hp, player->max_hp, player->shield,
                     false, ENEMY_WEAK, NULL, false);
      
      // Renderiza energia
      RenderEnergy(renderer);
      
      // Renderiza inimigos
      RenderEnemies(renderer);
      
      // Renderiza mão
      RenderPlayerHand(renderer);
      
      // Renderiza animações (textos flutuantes)
      RenderAnimations(renderer);
      
      // Info do combate
      RenderGameInfo(renderer);
    } else if (renderer->game->state == STATE_GAME_OVER || 
               renderer->game->state == STATE_VICTORY) {
      // Renderiza tela de game over / vitória
      RenderGameInfo(renderer);
    }
  }
  
  al_set_target_backbuffer(renderer->display);

  al_draw_scaled_bitmap(renderer->display_buffer, 0, 0, DISPLAY_BUFFER_WIDTH,
                        DISPLAY_BUFFER_HEIGHT, 0, 0, DISPLAY_WIDTH,
                        DISPLAY_HEIGHT, 0);

  al_flip_display();
}

void ClearRenderer(Renderer* renderer) {
  // Libera as imagens carregadas
  if (renderer->bg_image) al_destroy_bitmap(renderer->bg_image);
  if (renderer->player_image) al_destroy_bitmap(renderer->player_image);
  if (renderer->enemy_weak_image) al_destroy_bitmap(renderer->enemy_weak_image);
  if (renderer->enemy_strong_image) al_destroy_bitmap(renderer->enemy_strong_image);
  if (renderer->card_attack_image) al_destroy_bitmap(renderer->card_attack_image);
  if (renderer->card_defense_image) al_destroy_bitmap(renderer->card_defense_image);
  if (renderer->card_special_image) al_destroy_bitmap(renderer->card_special_image);
  
  al_destroy_display(renderer->display);
  al_destroy_bitmap(renderer->display_buffer);
  al_destroy_font(renderer->font);
}