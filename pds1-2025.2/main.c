// ============================================================================
// INCLUDES - Bibliotecas necessárias
// ============================================================================
#include <allegro5/allegro5.h>              // Biblioteca gráfica principal
#include <allegro5/allegro_image.h>         // Para carregar imagens (PNG, JPG)
#include <allegro5/allegro_primitives.h>    // Para desenhar formas (círculos, retângulos)
#include <stdio.h>                          // Para printf, sprintf
#include <stdlib.h>                         // Para malloc, free, rand
#include <time.h>                           // Para srand(time()) - seed aleatória
#include <string.h>                         // Para memset, strncpy
#include "constants.h"                      // Constantes do jogo (tamanhos, posições)
#include "renderer.h"                       // Funções de renderização
#include "utils.h"                          // Funções utilitárias (must_init, etc)
#include "structs.h"                        // Todas as structs do jogo

// ============================================================================
// DECLARAÇÕES FORWARD - Para evitar erros de ordem de compilação
// ============================================================================
bool is_combat_over(Combat *combat);        // Verifica se combate acabou
void start_player_turn(Combat *combat);     // Inicia turno do jogador

// ============================================================================
// FUNÇÃO AUXILIAR - Números Aleatórios
// ============================================================================
// Retorna um número aleatório entre min e max (inclusive)
int random_range(int min, int max) {
    return min + rand() % (max - min + 1);  // rand() % N dá 0 a N-1, então +1
}

// ============================================================================
// SISTEMA DE ANIMAÇÕES - Para efeitos visuais
// ============================================================================

// Inicializa o sistema de animações (zerando tudo)
void init_animation_system(AnimationSystem *anim) {
    // Zera todos os textos flutuantes (memset = preenche com zeros)
    memset(anim->floating_texts, 0, sizeof(anim->floating_texts));
    anim->screen_shake.active = false;      // Screen shake desativado
    anim->card_animation_index = -1;        // Nenhuma carta sendo animada (-1 = nenhuma)
    anim->card_animation_timer = 0;         // Timer zerado
}

// Adiciona um texto flutuante (ex: "-10" quando causa dano)
void add_floating_text(AnimationSystem *anim, const char *text, float x, float y, ALLEGRO_COLOR color) {
    // Procura um slot vazio no array de textos flutuantes
    for (int i = 0; i < 10; i++) {
        if (!anim->floating_texts[i].active) {  // Se está inativo, pode usar
            // Copia o texto (strncpy = copia no máximo 19 chars)
            strncpy(anim->floating_texts[i].text, text, 19);
            anim->floating_texts[i].text[19] = '\0';    // Garante terminador nulo
            anim->floating_texts[i].x = x;              // Posição X
            anim->floating_texts[i].y = y;              // Posição Y inicial
            anim->floating_texts[i].velocity_y = -2.0f; // Sobe 2 pixels por frame
            anim->floating_texts[i].timer = 60;         // Dura 60 frames (1 segundo a 60 FPS)
            anim->floating_texts[i].color = color;      // Cor do texto
            anim->floating_texts[i].active = true;      // Marca como ativo
            break;  // Encontrou um slot, pode sair do loop
        }
    }
}

// Ativa o efeito de tela tremendo (quando toma dano)
void trigger_screen_shake(AnimationSystem *anim, int duration, int intensity) {
    anim->screen_shake.active = true;           // Ativa o shake
    anim->screen_shake.duration = duration;     // Duração em frames
    anim->screen_shake.intensity = intensity;   // Intensidade (pixels de deslocamento)
}

// Atualiza todas as animações (chamado a cada frame)
void update_animations(AnimationSystem *anim) {
    // Atualiza cada texto flutuante
    for (int i = 0; i < 10; i++) {
        if (anim->floating_texts[i].active) {           // Se está ativo
            anim->floating_texts[i].y += anim->floating_texts[i].velocity_y;  // Move para cima
            if (--anim->floating_texts[i].timer <= 0)   // Decrementa timer (--x decrementa antes de usar)
                anim->floating_texts[i].active = false;  // Se timer chegou a 0, desativa
        }
    }
    // Atualiza screen shake
    if (anim->screen_shake.active && --anim->screen_shake.duration <= 0) 
        anim->screen_shake.active = false;  // Desativa quando duração chega a 0
    
    // Atualiza animação de carta
    if (anim->card_animation_timer > 0 && --anim->card_animation_timer <= 0) 
        anim->card_animation_index = -1;    // Remove índice quando animação termina
}

// ============================================================================
// SISTEMA DE CARTAS
// ============================================================================

// Cria uma carta com tipo, custo e efeito
Card create_card(CardType type, int cost, int effect) {
    Card card = {type, cost, effect};  // Inicialização de struct em uma linha
    return card;
}

// Inicializa uma pilha de cartas (aloca memória)
void init_card_pile(CardPile *pile, int capacity) {
    pile->cards = (Card*)malloc(capacity * sizeof(Card));  // Aloca array dinâmico
    pile->size = 0;         // Começa vazia
    pile->capacity = capacity;  // Capacidade máxima inicial
}

// Libera memória de uma pilha de cartas
void free_card_pile(CardPile *pile) {
    free(pile->cards);      // Libera o array
    pile->cards = NULL;     // Boa prática: zera o ponteiro
}

// Adiciona uma carta à pilha
void add_card_to_pile(CardPile *pile, Card card) {
    // Se está cheia, dobra a capacidade (crescimento dinâmico)
    if (pile->size >= pile->capacity) {
        pile->capacity *= 2;    // Dobra capacidade
        pile->cards = (Card*)realloc(pile->cards, pile->capacity * sizeof(Card));  // Realloca
    }
    pile->cards[pile->size++] = card;  // Adiciona e incrementa size (pós-incremento)
}

// Remove e retorna uma carta da pilha (pelo índice)
Card remove_card_from_pile(CardPile *pile, int index) {
    Card card = pile->cards[index];  // Salva a carta a ser removida
    // Move todas as cartas posteriores uma posição para trás
    for (int i = index; i < pile->size - 1; i++)
        pile->cards[i] = pile->cards[i + 1];  // Shift left
    pile->size--;  // Decrementa tamanho
    return card;   // Retorna a carta removida
}

// Embaralha uma pilha de cartas (algoritmo Fisher-Yates)
void shuffle_pile(CardPile *pile) {
    // Percorre do final para o início
    for (int i = pile->size - 1; i > 0; i--) {
        int j = rand() % (i + 1);       // Escolhe índice aleatório de 0 a i
        Card temp = pile->cards[i];     // Troca cards[i] com cards[j]
        pile->cards[i] = pile->cards[j];
        pile->cards[j] = temp;
    }
}

// ============================================================================
// SISTEMA DO JOGADOR
// ============================================================================

// Inicializa o jogador com 100 HP e pilhas vazias
void init_player(Player *player) {
    player->hp = player->max_hp = 100;  // Vida inicial e máxima = 100
    player->shield = 0;                  // Sem escudo inicial
    player->energy = 3;                  // 3 de energia por turno
    // Inicializa as 4 pilhas de cartas
    init_card_pile(&player->deck, 20);          // Baralho completo (20 cartas)
    init_card_pile(&player->draw_pile, 20);     // Pilha de compra
    init_card_pile(&player->discard_pile, 20);  // Pilha de descarte
    init_card_pile(&player->hand, 10);          // Mão (até 10 cartas)
}

// Libera toda a memória do jogador
void free_player(Player *player) {
    free_card_pile(&player->deck);
    free_card_pile(&player->draw_pile);
    free_card_pile(&player->discard_pile);
    free_card_pile(&player->hand);
}

// Constrói o baralho inicial de 20 cartas seguindo as regras
void build_initial_deck(Player *player) {
    int atk[4] = {0}, def[4] = {0};  // Contadores de cartas por custo (0,1,2,3)
    
    // === 10 CARTAS DE ATAQUE ===
    // Restrições: mín 1 de custo 0, mín 3 de custo 1, mín 1 de custo 2, mín 1 de custo 3
    for (int i = 0; i < 10; i++) {
        // Operador ternário encadeado para escolher custo baseado nas restrições
        int cost = (atk[0]==0) ? 0 :           // Se não tem de custo 0, adiciona um
                   (atk[1]<3) ? 1 :            // Se tem menos de 3 de custo 1, adiciona um
                   (atk[2]==0) ? 2 :           // Se não tem de custo 2, adiciona um
                   (atk[3]==0) ? 3 :           // Se não tem de custo 3, adiciona um
                   random_range(0,3);          // Senão, escolhe aleatório
        
        // Define efeito baseado no custo (quanto maior o custo, maior o efeito)
        int eff = (cost==0) ? random_range(1,5) :     // Custo 0: efeito 1-5
                  (cost==1) ? random_range(5,10) :    // Custo 1: efeito 5-10
                  (cost==2) ? random_range(10,15) :   // Custo 2: efeito 10-15
                  random_range(15,30);                // Custo 3: efeito 15-30
        
        atk[cost]++;  // Incrementa contador desse custo
        add_card_to_pile(&player->deck, create_card(CARD_ATTACK, cost, eff));
    }
    
    // === 8 CARTAS DE DEFESA ===
    // Restrições: mín 1 de custo 0, mín 3 de custo 1, mín 1 de custo 2, EXATAMENTE 1 de custo 3
    for (int i = 0; i < 8; i++) {
        int cost = (def[0]==0) ? 0 :           // Se não tem de custo 0, adiciona um
                   (def[1]<3) ? 1 :            // Se tem menos de 3 de custo 1, adiciona um
                   (def[2]==0) ? 2 :           // Se não tem de custo 2, adiciona um
                   (def[3]==0 && i==7) ? 3 :   // Se não tem de custo 3 E é a última carta, adiciona um
                   (def[3]==0) ? random_range(0,2) :  // Se não tem custo 3 mas não é última, 0-2
                   random_range(0,2);          // Já tem custo 3, então só 0-2
        
        int eff = (cost==0) ? random_range(1,5) :
                  (cost==1) ? random_range(5,10) :
                  (cost==2) ? random_range(10,15) :
                  random_range(15,30);
        
        def[cost]++;
        add_card_to_pile(&player->deck, create_card(CARD_DEFENSE, cost, eff));
    }
    
    // === 2 CARTAS ESPECIAIS ===
    // Sempre custo 0, efeito 0 (não usa efeito)
    add_card_to_pile(&player->deck, create_card(CARD_SPECIAL, 0, 0));
    add_card_to_pile(&player->deck, create_card(CARD_SPECIAL, 0, 0));
}

// ============================================================================
// SISTEMA DE INIMIGOS
// ============================================================================

// Cria um inimigo (fraco ou forte) com IA aleatória
Enemy create_enemy(EnemyType type) {
    // Inicializa struct com valores padrão
    Enemy e = {type, 0, 0, 0, NULL, 0, 0, true};  // true = is_alive
    
    if (type == ENEMY_WEAK) {
        // === INIMIGO FRACO ===
        e.hp = e.max_hp = random_range(10, 30);     // HP entre 10-30
        e.num_actions = random_range(1, 2);         // 1 ou 2 ações
        e.actions = (EnemyAction*)malloc(e.num_actions * sizeof(EnemyAction));
        
        // Primeira ação sempre ataque (regra do enunciado)
        e.actions[0] = (EnemyAction){ACTION_ATTACK, random_range(1, 10)};
        
        // Se tem 2 ações, segunda é aleatória (ataque ou defesa)
        if (e.num_actions == 2)
            e.actions[1] = (EnemyAction){(rand()%2) ? ACTION_ATTACK : ACTION_DEFENSE, random_range(1, 10)};
    
    } else {
        // === INIMIGO FORTE ===
        e.hp = e.max_hp = random_range(40, 100);    // HP entre 40-100
        e.num_actions = random_range(2, 3);         // 2 ou 3 ações
        e.actions = (EnemyAction*)malloc(e.num_actions * sizeof(EnemyAction));
        
        int cost1 = 0;  // Contador de ações de custo 1 (máximo 1 permitido)
        
        // Cria cada ação
        for (int i = 0; i < e.num_actions; i++) {
            // Escolhe custo 1, 2 ou 3 (máximo uma ação de custo 1)
            int c = (cost1==0 && i==0) ? random_range(1,3) :    // Primeira: 1-3
                    (cost1>0) ? random_range(2,3) :             // Já tem custo 1: 2-3
                    random_range(1,3);                          // Senão: 1-3
            
            if (c==1) cost1++;  // Se escolheu 1, incrementa contador
            
            // Valor baseado no custo
            int v = (c==1) ? random_range(5,10) :
                    (c==2) ? random_range(10,15) :
                    random_range(15,30);
            
            // Tipo aleatório (ataque ou defesa)
            e.actions[i] = (EnemyAction){(rand()%2) ? ACTION_ATTACK : ACTION_DEFENSE, v};
        }
        
        // GARANTE pelo menos uma ação de ataque (regra do enunciado)
        bool atk = false;
        for (int i = 0; i < e.num_actions; i++) 
            if (e.actions[i].type == ACTION_ATTACK) atk = true;
        if (!atk) e.actions[0].type = ACTION_ATTACK;  // Se não tem, força primeira
    }
    
    return e;
}

// Libera memória de um inimigo
void free_enemy(Enemy *e) { 
    free(e->actions);  // Libera array de ações
}

// ============================================================================
// SISTEMA DE COMBATE
// ============================================================================

// Cria um novo combate com 2 inimigos
Combat* create_combat(Player *p) {
    Combat *c = (Combat*)malloc(sizeof(Combat));  // Aloca combate
    c->player = p;                      // Referência ao jogador
    c->num_enemies = c->enemies_alive = 2;  // Sempre 2 inimigos
    c->selected_card = c->selected_enemy = -1;  // Nada selecionado inicialmente
    c->player_turn = c->combat_active = true;   // Turno do jogador, combate ativo
    c->enemies = (Enemy*)malloc(2 * sizeof(Enemy));  // Aloca 2 inimigos
    
    bool strong = (rand()%100 < 5);  // 5% de chance de inimigo forte
    c->enemies[0] = create_enemy(strong ? ENEMY_STRONG : ENEMY_WEAK);  // Primeiro inimigo
    c->enemies[1] = create_enemy(ENEMY_WEAK);  // Segundo sempre fraco (no máximo 1 forte)
    
    return c;
}

// Libera memória de um combate
void free_combat(Combat *c) {
    if (!c) return;  // Se NULL, não faz nada
    for (int i = 0; i < c->num_enemies; i++) free_enemy(&c->enemies[i]);  // Libera cada inimigo
    free(c->enemies);  // Libera array de inimigos
    free(c);           // Libera o combate
}

// Compra N cartas da pilha de compra para a mão
void draw_cards(Player *p, int n) {
    for (int i = 0; i < n; i++) {
        // Se pilha de compra vazia
        if (p->draw_pile.size == 0) {
            if (p->discard_pile.size == 0) break;  // Se descarte também vazio, para
            
            // EMBARALHA DESCARTE E TRANSFORMA EM PILHA DE COMPRA
            for (int j = 0; j < p->discard_pile.size; j++)
                add_card_to_pile(&p->draw_pile, p->discard_pile.cards[j]);
            p->discard_pile.size = 0;  // Esvazia descarte
            shuffle_pile(&p->draw_pile);  // Embaralha nova pilha de compra
        }
        // Compra do topo (última posição do array)
        if (p->draw_pile.size > 0)
            add_card_to_pile(&p->hand, remove_card_from_pile(&p->draw_pile, p->draw_pile.size-1));
    }
}

// Inicia o turno do jogador
void start_player_turn(Combat *c) {
    c->player->energy = 3;      // Reseta energia para 3
    c->player->shield = 0;      // Remove todo o escudo
    draw_cards(c->player, 5);   // Compra 5 cartas
    c->player_turn = true;      // Marca como turno do jogador
    c->selected_card = 0;       // Seleciona primeira carta
    // Seleciona primeiro inimigo vivo
    for (int i = 0; i < c->num_enemies; i++)
        if (c->enemies[i].is_alive) { c->selected_enemy = i; break; }
}

// Inicia um combate (embaralha deck e começa primeiro turno)
void start_combat(Combat *c) {
    c->player->draw_pile.size = 0;  // Limpa pilha de compra
    // Copia deck para pilha de compra
    for (int i = 0; i < c->player->deck.size; i++)
        add_card_to_pile(&c->player->draw_pile, c->player->deck.cards[i]);
    shuffle_pile(&c->player->draw_pile);  // Embaralha
    c->player->hand.size = c->player->discard_pile.size = 0;  // Limpa mão e descarte
    start_player_turn(c);  // Inicia primeiro turno
}

// Causa dano a um inimigo (primeiro no escudo, depois na vida)
void deal_damage_to_enemy(Enemy *e, int dmg) {
    if (e->shield > 0) {  // Se tem escudo
        if (e->shield >= dmg) {  // Se escudo absorve todo dano
            e->shield -= dmg; 
            return;  // Termina aqui
        }
        // Escudo não absorve tudo
        dmg -= e->shield;  // Subtrai o que o escudo absorveu
        e->shield = 0;     // Remove escudo
    }
    // Aplica dano restante na vida
    e->hp -= dmg;
    if (e->hp <= 0) { 
        e->hp = 0; 
        e->is_alive = false;  // Marca como morto
    }
}

// Causa dano ao jogador (mesma lógica do inimigo)
void deal_damage_to_player(Player *p, int dmg) {
    if (p->shield > 0) {
        if (p->shield >= dmg) { 
            p->shield -= dmg; 
            return; 
        }
        dmg -= p->shield;
        p->shield = 0;
    }
    p->hp -= dmg;
    if (p->hp < 0) p->hp = 0;  // Vida não fica negativa
}

// Verifica se jogador pode jogar uma carta (tem energia suficiente)
bool can_play_card(Player *p, Card c) { 
    return p->energy >= c.cost;  // Retorna true se energia >= custo
}

// Verifica se o combate acabou
bool is_combat_over(Combat *c) {
    if (c->player->hp <= 0) return true;  // Jogador morreu = acabou
    
    // Conta inimigos vivos
    int alive = 0;
    for (int i = 0; i < c->num_enemies; i++) 
        if (c->enemies[i].is_alive) alive++;
    
    c->enemies_alive = alive;  // Atualiza contador
    return alive == 0;  // Se nenhum vivo, combate acabou
}

// Verifica se jogador venceu o combate
bool did_player_win(Combat *c) { 
    return c->enemies_alive == 0 && c->player->hp > 0;  // Todos mortos E jogador vivo
}

// Joga uma carta
void play_card(Combat *c, int idx, int tgt) {
    Player *p = c->player;
    Card card = p->hand.cards[idx];  // Pega a carta
    
    if (!can_play_card(p, card)) return;  // Se não pode jogar, retorna
    
    p->energy -= card.cost;  // Gasta energia
    
    // Aplica efeito baseado no tipo
    if (card.type == CARD_ATTACK && tgt >= 0 && c->enemies[tgt].is_alive)
        deal_damage_to_enemy(&c->enemies[tgt], card.effect);  // ATAQUE: causa dano
    
    else if (card.type == CARD_DEFENSE)
        p->shield += card.effect;  // DEFESA: adiciona escudo
    
    else if (card.type == CARD_SPECIAL) {
        // ESPECIAL: descarta mão e compra 5 novas
        while (p->hand.size > 0) 
            add_card_to_pile(&p->discard_pile, remove_card_from_pile(&p->hand, 0));
        draw_cards(p, 5);
        return;  // Especial não vai pro descarte ainda
    }
    
    // Move carta da mão para o descarte
    add_card_to_pile(&p->discard_pile, remove_card_from_pile(&p->hand, idx));
}

// Executa o turno de todos os inimigos
void execute_enemy_turn(Combat *c) {
    // Remove escudo de todos os inimigos
    for (int i = 0; i < c->num_enemies; i++) 
        c->enemies[i].shield = 0;
    
    // Cada inimigo vivo executa sua ação
    for (int i = 0; i < c->num_enemies; i++) {
        if (!c->enemies[i].is_alive) continue;  // Pula inimigos mortos
        
        Enemy *e = &c->enemies[i];
        EnemyAction a = e->actions[e->current_action_index];  // Pega próxima ação
        
        // Executa ação
        if (a.type == ACTION_ATTACK) 
            deal_damage_to_player(c->player, a.value);  // Ataca jogador
        else 
            e->shield += a.value;  // Se defende
        
        // Avança índice da IA (circular: volta ao início quando chega no fim)
        e->current_action_index = (e->current_action_index + 1) % e->num_actions;
    }
}

// Encerra o turno do jogador
void end_player_turn(Combat *c) {
    // Descarta toda a mão
    while (c->player->hand.size > 0)
        add_card_to_pile(&c->player->discard_pile, remove_card_from_pile(&c->player->hand, 0));
    
    c->player_turn = false;     // Marca como turno dos inimigos
    execute_enemy_turn(c);      // Executa turno dos inimigos
    
    if (!is_combat_over(c))     // Se combate não acabou
        start_player_turn(c);    // Inicia novo turno do jogador
}

// ============================================================================
// ESTADO DO JOGO
// ============================================================================

// Inicializa o estado geral do jogo
void init_game_state(GameState *g) {
    srand(time(NULL));          // Inicializa seed aleatória com timestamp atual
    init_player(&g->player);    // Inicializa jogador
    build_initial_deck(&g->player);  // Cria baralho de 20 cartas
    g->current_combat = NULL;   // Sem combate inicialmente
    g->combats_won = 0;         // Nenhum combate vencido
    g->game_over = g->game_won = false;  // Jogo não acabou
    g->state = STATE_MENU;      // Começa no MENU
    g->menu_selected = 0;       // Opção PLAY selecionada (0=PLAY, 1=QUIT)
    init_animation_system(&g->animations);  // Inicializa animações
}

// Libera toda a memória do jogo
void free_game_state(GameState *g) {
    free_player(&g->player);
    if (g->current_combat) free_combat(g->current_combat);
}

// ============================================================================
// INPUT - MENU
// ============================================================================

// Processa input no menu
void HandleMenuInput(GameState* g, unsigned char* k) {
    // SETA CIMA: seleciona PLAY
    if (k[ALLEGRO_KEY_UP] & GAME_KEY_SEEN) { 
        g->menu_selected = 0; 
        k[ALLEGRO_KEY_UP] &= ~GAME_KEY_SEEN;  // Remove flag SEEN (já processou)
    }
    
    // SETA BAIXO: seleciona QUIT
    if (k[ALLEGRO_KEY_DOWN] & GAME_KEY_SEEN) { 
        g->menu_selected = 1; 
        k[ALLEGRO_KEY_DOWN] &= ~GAME_KEY_SEEN; 
    }
    
    // ENTER: confirma seleção
    if (k[ALLEGRO_KEY_ENTER] & GAME_KEY_SEEN) {
        if (g->menu_selected == 0) {  // Se PLAY selecionado
            g->state = STATE_COMBAT;  // Muda para estado de combate
            g->current_combat = create_combat(&g->player);  // Cria combate
            start_combat(g->current_combat);  // Inicia combate
        } else {  // Se QUIT selecionado
            g->game_over = true;  // Encerra jogo
        }
        k[ALLEGRO_KEY_ENTER] &= ~GAME_KEY_SEEN;
    }
}

// ============================================================================
// INPUT - COMBATE
// ============================================================================

// Processa input durante o combate
void HandleInput(GameState* g, unsigned char* k) {
    if (!g->current_combat || !g->current_combat->combat_active) return;  // Se não há combate, retorna
    
    Combat* c = g->current_combat;
    Player* p = c->player;
    
    // === TECLAS DE DEBUG ===
    // ESPAÇO: mata todos os inimigos
    if (k[ALLEGRO_KEY_SPACE] & GAME_KEY_SEEN) {
        for (int i = 0; i < 2; i++) { 
            c->enemies[i].hp = 0; 
            c->enemies[i].is_alive = false; 
        }
        k[ALLEGRO_KEY_SPACE] &= ~GAME_KEY_SEEN;
    }
    
    // X: reduz vida do jogador a 1
    if (k[ALLEGRO_KEY_X] & GAME_KEY_SEEN) { 
        p->hp = 1; 
        k[ALLEGRO_KEY_X] &= ~GAME_KEY_SEEN; 
    }
    
    // ESC: encerra turno
    if (k[ALLEGRO_KEY_ESCAPE] & GAME_KEY_SEEN) { 
        if (c->player_turn) end_player_turn(c);  // Só encerra se for turno do jogador
        k[ALLEGRO_KEY_ESCAPE] &= ~GAME_KEY_SEEN; 
    }
    
    if (!c->player_turn) return;  // Se não é turno do jogador, ignora resto do input
    
    // === NAVEGAÇÃO ENTRE CARTAS ===
    // SETA DIREITA: próxima carta
    if (k[ALLEGRO_KEY_RIGHT] & GAME_KEY_SEEN) {
        if (p->hand.size > 0) {  // Se tem cartas na mão
            c->selected_card = (c->selected_card + 1) % p->hand.size;  // Circular: volta ao início
        }
        k[ALLEGRO_KEY_RIGHT] &= ~GAME_KEY_SEEN;
    }
    
    // SETA ESQUERDA: carta anterior
    if (k[ALLEGRO_KEY_LEFT] & GAME_KEY_SEEN) {
        if (p->hand.size > 0) { 
            c->selected_card--;  // Decrementa
            if (c->selected_card < 0) c->selected_card = p->hand.size - 1;  // Se ficou negativo, vai pro fim
        }
        k[ALLEGRO_KEY_LEFT] &= ~GAME_KEY_SEEN;
    }
    
    // === NAVEGAÇÃO ENTRE INIMIGOS ===
    // SETA CIMA: próximo inimigo (pula mortos)
    if (k[ALLEGRO_KEY_UP] & GAME_KEY_SEEN) {
        int a = 0;  // Contador de tentativas
        do { 
            c->selected_enemy = (c->selected_enemy + 1) % 2;  // Alterna entre 0 e 1
        } while (!c->enemies[c->selected_enemy].is_alive && ++a < 2);  // Pula se morto
        k[ALLEGRO_KEY_UP] &= ~GAME_KEY_SEEN;
    }
    
    // SETA BAIXO: inimigo anterior (pula mortos)
    if (k[ALLEGRO_KEY_DOWN] & GAME_KEY_SEEN) {
        int a = 0;
        do { 
            c->selected_enemy--; 
            if (c->selected_enemy < 0) c->selected_enemy = 1;  // Circular
        } while (!c->enemies[c->selected_enemy].is_alive && ++a < 2);
        k[ALLEGRO_KEY_DOWN] &= ~GAME_KEY_SEEN;
    }
    
    // === JOGAR CARTA ===
    // ENTER: joga a carta selecionada
    if (k[ALLEGRO_KEY_ENTER] & GAME_KEY_SEEN) {
        // Verifica se há carta selecionada
        if (c->selected_card >= 0 && c->selected_card < p->hand.size) {
            Card card = p->hand.cards[c->selected_card];  // Pega a carta
            
            if (can_play_card(p, card)) {  // Se tem energia suficiente
                // Inicia animação da carta
                g->animations.card_animation_index = c->selected_card;
                g->animations.card_animation_timer = 20;  // 20 frames de animação
                
                // === CARTA DE ATAQUE ===
                if (card.type == CARD_ATTACK && c->enemies[c->selected_enemy].is_alive) {
                    int old = c->enemies[c->selected_enemy].hp;  // Guarda HP antes
                    play_card(c, c->selected_card, c->selected_enemy);  // Joga carta
                    int dmg = old - c->enemies[c->selected_enemy].hp;  // Calcula dano causado
                    
                    if (dmg > 0) {  // Se causou dano
                        char txt[20]; 
                        sprintf(txt, "-%d", dmg);  // Formata texto "-X"
                        // Posição X do inimigo (aproximada)
                        float ex = (c->selected_enemy == 0) ? 1280 : 1580;
                        // Adiciona texto flutuante vermelho
                        add_floating_text(&g->animations, txt, ex, 475, al_map_rgb(255,100,100));
                        // Ativa screen shake
                        trigger_screen_shake(&g->animations, 10, 5);
                    }
                
                // === CARTA DE DEFESA ===
                } else if (card.type == CARD_DEFENSE) {
                    int old = p->shield;  // Guarda escudo antes
                    play_card(c, c->selected_card, -1);  // Joga carta (sem alvo)
                    
                    if (p->shield - old > 0) {  // Se ganhou escudo
                        char txt[20]; 
                        sprintf(txt, "+%d", p->shield - old);  // Formata texto "+X"
                        // Adiciona texto flutuante azul
                        add_floating_text(&g->animations, txt, 300, 400, al_map_rgb(100,150,255));
                    }
                
                // === CARTA ESPECIAL ===
                } else {
                    play_card(c, c->selected_card, -1);  // Joga carta
                    // Adiciona texto "NOVA MAO!" roxo
                    add_floating_text(&g->animations, "NOVA MAO!", 960, 540, al_map_rgb(200,100,255));
                }
                
                // Ajusta índice se ficou fora do range (carta foi removida)
                if (c->selected_card >= p->hand.size) 
                    c->selected_card = p->hand.size - 1;
            }
        }
        k[ALLEGRO_KEY_ENTER] &= ~GAME_KEY_SEEN;
    }
}

// ============================================================================
// UPDATE - Atualiza lógica do jogo
// ============================================================================

// Atualiza o estado do jogo (chamado a cada frame)
void UpdateGame(GameState* g) {
    update_animations(&g->animations);  // Atualiza todas as animações
    
    // Se está no menu ou jogo acabou, não faz nada
    if (g->state == STATE_MENU || g->game_over) return;
    
    // Se está em combate mas não há combate criado, cria um
    if (g->state == STATE_COMBAT && !g->current_combat) {
        g->current_combat = create_combat(&g->player);
        start_combat(g->current_combat);
    }
    
    // Verifica se combate acabou
    if (g->current_combat && is_combat_over(g->current_combat)) {
        if (did_player_win(g->current_combat)) {  // Se jogador venceu
            if (++g->combats_won >= 10) {  // Se venceu 10 combates (pré-incremento)
                g->game_won = g->game_over = true;  // VITÓRIA!
                g->state = STATE_VICTORY;
            } else {  // Ainda não venceu todos
                free_combat(g->current_combat);  // Libera combate atual
                g->current_combat = NULL;  // Próximo combate será criado no próximo frame
            }
        } else {  // Se jogador morreu
            g->game_over = true;  // GAME OVER
            g->state = STATE_GAME_OVER;
        }
    }
}

// ============================================================================
// MAIN - Função principal
// ============================================================================

int main() {
    // === INICIALIZAÇÃO DO ALLEGRO ===
    must_init(al_init(), "allegro");                        // Inicializa Allegro
    must_init(al_init_image_addon(), "image");              // Addon de imagens
    must_init(al_init_primitives_addon(), "primitives");    // Addon de formas
    must_init(al_install_keyboard(), "keyboard");           // Instala teclado
    
    // === CRIA TIMER E FILA DE EVENTOS ===
    ALLEGRO_TIMER* timer = al_create_timer(1.0/60.0);  // Timer de 60 FPS (1/60 segundos)
    ALLEGRO_EVENT_QUEUE* queue = al_create_event_queue();  // Fila para eventos
    must_init(timer, "timer");
    must_init(queue, "queue");
    
    // === INICIALIZA RENDERER ===
    Renderer renderer;
    FillRenderer(&renderer);  // Cria display, fonte, etc
    
    // === INICIALIZA JOGO ===
    GameState game;
    init_game_state(&game);  // Inicializa jogador, baralho, estado
    renderer.game = &game;   // Conecta renderer ao jogo
    
    // === INICIALIZA TECLADO ===
    unsigned char keys[ALLEGRO_KEY_MAX];  // Array para estado de cada tecla
    ClearKeyboardKeys(keys);  // Zera todas as teclas
    
    // === REGISTRA FONTES DE EVENTOS ===
    al_register_event_source(queue, al_get_keyboard_event_source());  // Eventos de teclado
    al_register_event_source(queue, al_get_timer_event_source(timer));  // Eventos do timer
    al_register_event_source(queue, al_get_display_event_source(renderer.display));  // Eventos da janela
    
    al_start_timer(timer);  // Inicia o timer (começa a gerar eventos)
    
    // ========================================================================
    // GAME LOOP - Loop principal do jogo
    // ========================================================================
    while (1) {  // Loop infinito até break
        ALLEGRO_EVENT e;  // Variável para guardar evento
        al_wait_for_event(queue, &e);  // BLOQUEIA até receber um evento
        
        // === EVENTO DE TIMER (60x por segundo) ===
        if (e.type == ALLEGRO_EVENT_TIMER) {
            // Verifica se apertou Q (sair)
            if (keys[ALLEGRO_KEY_Q]) break;  // Sai do loop
            
            // Processa input apropriado
            (game.state == STATE_MENU) ? HandleMenuInput(&game, keys) : HandleInput(&game, keys);
            
            UpdateGame(&game);  // Atualiza lógica do jogo
            
            // Limpa flags SEEN de todas as teclas (já foram processadas)
            for (int i = 0; i < ALLEGRO_KEY_MAX; i++) 
                keys[i] &= ~GAME_KEY_SEEN;
            
            Render(&renderer);  // Renderiza tudo na tela
        
        // === EVENTO DE TECLA PRESSIONADA ===
        } else if (e.type == ALLEGRO_EVENT_KEY_DOWN) {
            // Marca tecla como SEEN (visto) e DOWN (pressionado)
            keys[e.keyboard.keycode] = GAME_KEY_SEEN | GAME_KEY_DOWN;
        
        // === EVENTO DE TECLA SOLTA ===
        } else if (e.type == ALLEGRO_EVENT_KEY_UP) {
            // Remove flag DOWN (mas mantém SEEN até próximo frame)
            keys[e.keyboard.keycode] &= ~GAME_KEY_DOWN;
        
        // === EVENTO DE FECHAR JANELA (botão X) ===
        } else if (e.type == ALLEGRO_EVENT_DISPLAY_CLOSE) {
            break;  // Sai do loop
        }
    }
    
    // === LIMPEZA E ENCERRAMENTO ===
    free_game_state(&game);          // Libera toda memória do jogo
    al_destroy_timer(timer);         // Destroi timer
    al_destroy_event_queue(queue);   // Destroi fila de eventos
    ClearRenderer(&renderer);        // Libera recursos do renderer
    
    return 0;  // Programa terminou com sucesso
}

// ============================================================================
// FIM DO CÓDIGO
// ============================================================================
// 
// EXPLICAÇÃO GERAL DO FLUXO:
// 
// 1. INICIALIZAÇÃO:
//    - Allegro, timer, eventos, renderer
//    - Cria jogador com baralho de 20 cartas
//    - Estado inicial: MENU
// 
// 2. GAME LOOP (60 FPS):
//    - Espera eventos (timer, teclado, janela)
//    - A cada tick do timer (1/60s):
//      * Processa input (menu ou combate)
//      * Atualiza lógica (animações, combate)
//      * Renderiza tudo
// 
// 3. ESTADOS DO JOGO:
//    - STATE_MENU: Menu inicial (PLAY/QUIT)
//    - STATE_COMBAT: Em combate
//    - STATE_GAME_OVER: Jogador morreu
//    - STATE_VICTORY: Venceu 10 combates
// 
// 4. SISTEMA DE CARTAS:
//    - Baralho (deck): 20 cartas fixas
//    - Pilha de compra (draw_pile): embaralhada a cada combate
//    - Mão (hand): até 5 cartas por turno
//    - Descarte (discard_pile): cartas jogadas
//    - Quando draw_pile acaba, embaralha discard_pile
// 
// 5. COMBATE:
//    - Turnos alternados (jogador → inimigos → jogador...)
//    - Jogador: 3 energia, compra 5 cartas, joga cartas
//    - Inimigos: executam ações em sequência (IA cíclica)
//    - Escudo reseta todo turno
//    - Combate acaba quando todos inimigos morrem OU jogador morre
// 
// 6. ANIMAÇÕES:
//    - Textos flutuantes: números de dano/escudo sobem e desaparecem
//    - Screen shake: tela treme quando toma dano
//    - Carta animada: carta sobe quando é jogada
// 
// 7. MEMÓRIA:
//    - Tudo alocado dinamicamente (malloc)
//    - Arrays crescem automaticamente (realloc)
//    - Tudo liberado no final (free)
// 
// ============================================================================

    