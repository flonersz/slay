#ifndef STRUCTS_H
#define STRUCTS_H

#include <stdbool.h>
#include <allegro5/allegro5.h>

// ============================================================================
// ENUMERAÇÕES
// ============================================================================

// Estados do jogo
typedef enum {
    STATE_MENU,
    STATE_COMBAT,
    STATE_GAME_OVER,
    STATE_VICTORY
} GameStateType;

// Tipos de cartas
typedef enum {
    CARD_ATTACK,
    CARD_DEFENSE,
    CARD_SPECIAL
} CardType;

// Tipos de ações dos inimigos
typedef enum {
    ACTION_ATTACK,
    ACTION_DEFENSE
} ActionType;

// Tipos de inimigos
typedef enum {
    ENEMY_WEAK,
    ENEMY_STRONG
} EnemyType;

// ============================================================================
// ESTRUTURAS DE ANIMAÇÃO
// ============================================================================

typedef struct {
    char text[20];
    float x, y;
    float velocity_y;
    int timer;
    ALLEGRO_COLOR color;
    bool active;
} FloatingText;

typedef struct {
    int duration;
    int intensity;
    bool active;
} ScreenShake;

typedef struct {
    FloatingText floating_texts[10];
    ScreenShake screen_shake;
    int card_animation_index;
    int card_animation_timer;
} AnimationSystem;

// ============================================================================
// ESTRUTURAS DE CARTAS
// ============================================================================

typedef struct {
    CardType type;
    int cost;
    int effect;
} Card;

typedef struct {
    Card *cards;
    int size;
    int capacity;
} CardPile;

// ============================================================================
// ESTRUTURAS DE COMBATE
// ============================================================================

typedef struct {
    ActionType type;
    int value;
} EnemyAction;

typedef struct {
    EnemyType type;
    int hp;
    int max_hp;
    int shield;
    EnemyAction *actions;
    int num_actions;
    int current_action_index;
    bool is_alive;
} Enemy;

typedef struct {
    int hp;
    int max_hp;
    int shield;
    int energy;
    CardPile deck;
    CardPile draw_pile;
    CardPile discard_pile;
    CardPile hand;
} Player;

typedef struct {
    Player *player;
    Enemy *enemies;
    int num_enemies;
    int enemies_alive;
    int selected_card;
    int selected_enemy;
    bool player_turn;
    bool combat_active;
} Combat;

typedef struct {
    Player player;
    Combat *current_combat;
    int combats_won;
    bool game_over;
    bool game_won;
    GameStateType state;
    int menu_selected;
    AnimationSystem animations;
} GameState;

#endif