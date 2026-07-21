#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <SDL2/SDL.h>

// Screen dimensions (original Pac-Man resolution scaled up)
#define SCREEN_WIDTH 672    // 224 * 3
#define SCREEN_HEIGHT 732   // 248 * 3 (slightly more for HUD)
#define TILE_SIZE 24        // 8 * 3 (scaled up from original 8x8)
#define GRID_WIDTH 28       // Original Pac-Man grid
#define GRID_HEIGHT 31      // Original Pac-Man grid (with HUD)

// Game constants (original Pac-Man values)
#define PAC_SPEED 0.085f
#define GHOST_SPEED 0.075f
#define GHOST_FRIGHT_SPEED 0.055f
#define GHOST_SCATTER_SPEED 0.065f
#define FRIGHT_DURATION 480  // 8 seconds at 60fps
#define SCATTER_DURATION 420 // 7 seconds
#define CHASE_DURATION 1200  // 20 seconds

// Directions
typedef enum {
    DIR_UP,
    DIR_DOWN,
    DIR_LEFT,
    DIR_RIGHT,
    DIR_NONE
} Direction;

// Colors (original Pac-Man colors)
#define COLOR_BLACK   0x00, 0x00, 0x00, 0xFF
#define COLOR_BLUE    0x21, 0x21, 0xDE, 0xFF
#define COLOR_PINK    0xFF, 0xB8, 0xFF, 0xFF
#define COLOR_CYAN    0x00, 0xFF, 0xFF, 0xFF
#define COLOR_ORANGE  0xFF, 0xB8, 0x51, 0xFF
#define COLOR_RED     0xFF, 0x00, 0x00, 0xFF
#define COLOR_YELLOW  0xFF, 0xFF, 0x00, 0xFF
#define COLOR_WHITE   0xFF, 0xFF, 0xFF, 0xFF
#define COLOR_DOT     0xFF, 0xB8, 0xAE, 0xFF

// Ghost states
typedef enum {
    GHOST_CHASE,
    GHOST_SCATTER,
    GHOST_FRIGHT,
    GHOST_EATEN,
    GHOST_HOME
} GhostState;

// Map (1 = wall, 0 = dot, 2 = power pellet, 3 = empty, 4 = ghost house)
int map[GRID_HEIGHT][GRID_WIDTH] = {
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,2,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,2,1},
    {1,0,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,0,1},
    {1,0,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,0,1},
    {1,0,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,0,1,1,1,1,1,3,1,1,3,1,1,1,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,1,1,1,3,1,1,3,1,1,1,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,3,3,3,3,3,3,3,3,3,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,1,1,1,4,4,1,1,1,3,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,1,4,4,4,4,4,4,1,3,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,3,3,3,1,4,4,4,4,4,4,1,3,3,3,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,1,4,4,4,4,4,4,1,3,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,1,1,1,1,1,1,1,1,3,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,3,3,3,3,3,3,3,3,3,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,1,1,1,1,1,1,1,1,3,1,1,0,1,1,1,1,1,1},
    {1,1,1,1,1,1,0,1,1,3,1,1,1,1,1,1,1,1,3,1,1,0,1,1,1,1,1,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,0,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,0,1},
    {1,0,1,1,1,1,0,1,1,1,1,1,0,1,1,0,1,1,1,1,1,0,1,1,1,1,0,1},
    {1,2,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,2,1},
    {1,1,1,0,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,0,1,1,1},
    {1,1,1,0,1,1,0,1,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,1,0,1,1,1},
    {1,0,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,1},
    {1,0,1,1,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1},
    {1,0,1,1,1,1,1,1,1,1,1,1,0,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1},
    {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
    {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
};

// Ghost structure
typedef struct {
    float x, y;
    float start_x, start_y;
    Direction dir;
    Direction next_dir;
    GhostState state;
    int color_r, color_g, color_b;
    char name[10];
    bool in_house;
    bool eaten;
    int frightened_timer;
    int scatter_timer;
    int chase_timer;
    int release_timer;
} Ghost;

// Pac-Man structure
typedef struct {
    float x, y;
    Direction dir;
    Direction next_dir;
    int mouth_angle;
    bool mouth_open;
    int mouth_timer;
} PacMan;

// Game state
typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    bool running;
    PacMan pac;
    Ghost ghosts[4];
    int score;
    int lives;
    int level;
    int dots_remaining;
    int total_dots;
    bool frightened_mode;
    int frightened_timer;
    bool scatter_mode;
    int scatter_timer;
    bool chase_mode;
    int chase_timer;
    bool game_over;
    bool win;
    int frame_count;
    int fruit_timer;
    int fruit_spawned;
} Game;

// Function prototypes
bool init_game(Game* game);
void cleanup_game(Game* game);
void handle_events(Game* game);
void update(Game* game);
void render(Game* game);
void reset_game(Game* game);
void reset_level(Game* game);
void reset_pacman(Game* game);
void reset_ghosts(Game* game);
void init_ghosts(Game* game);
Direction get_reverse_direction(Direction dir);
bool can_move(float x, float y, Direction dir);
void move_pacman(Game* game);
void move_ghosts(Game* game);
void move_ghost(Game* game, int index);
void check_collisions(Game* game);
void eat_dot(Game* game, int x, int y);
void eat_ghost(Game* game, int index);
void draw_map(Game* game);
void draw_pacman(Game* game);
void draw_ghost(Game* game, Ghost* ghost);
void draw_hud(Game* game);
void draw_ghost_house(Game* game);

// Helper functions
float abs_float(float x) { return x < 0 ? -x : x; }
float distance(float x1, float y1, float x2, float y2) {
    return sqrt((x2-x1)*(x2-x1) + (y2-y1)*(y2-y1));
}

int main(int argc, char* argv[]) {
    Game game = {0};
    
    if (!init_game(&game)) {
        printf("Failed to initialize game!\n");
        return -1;
    }
    
    while (game.running) {
        handle_events(&game);
        update(&game);
        render(&game);
        SDL_Delay(16); // ~60 FPS
    }
    
    cleanup_game(&game);
    return 0;
}

bool init_game(Game* game) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return false;
    }
    
    game->window = SDL_CreateWindow("PAC-MAN 1:1 Replica",
                                    SDL_WINDOWPOS_UNDEFINED,
                                    SDL_WINDOWPOS_UNDEFINED,
                                    SCREEN_WIDTH,
                                    SCREEN_HEIGHT,
                                    SDL_WINDOW_SHOWN);
    if (!game->window) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }
    
    game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_ACCELERATED);
    if (!game->renderer) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }
    
    reset_game(game);
    game->running = true;
    return true;
}

void cleanup_game(Game* game) {
    SDL_DestroyRenderer(game->renderer);
    SDL_DestroyWindow(game->window);
    SDL_Quit();
}

void reset_game(Game* game) {
    game->score = 0;
    game->lives = 3;
    game->level = 1;
    game->game_over = false;
    game->win = false;
    game->frame_count = 0;
    game->fruit_timer = 0;
    game->fruit_spawned = 0;
    game->frightened_mode = false;
    game->frightened_timer = 0;
    game->scatter_mode = true;
    game->scatter_timer = SCATTER_DURATION;
    game->chase_mode = false;
    game->chase_timer = 0;
    
    reset_level(game);
}

void reset_level(Game* game) {
    // Count dots
    game->total_dots = 0;
    for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
            if (map[y][x] == 0 || map[y][x] == 2) {
                game->total_dots++;
            }
        }
    }
    game->dots_remaining = game->total_dots;
    
    reset_pacman(game);
    reset_ghosts(game);
}

void reset_pacman(Game* game) {
    game->pac.x = 13.5f;  // Starting position (center)
    game->pac.y = 23.0f;
    game->pac.dir = DIR_NONE;
    game->pac.next_dir = DIR_NONE;
    game->pac.mouth_angle = 0;
    game->pac.mouth_open = true;
    game->pac.mouth_timer = 0;
}

void reset_ghosts(Game* game) {
    init_ghosts(game);
}

void init_ghosts(Game* game) {
    // Blinky (Red) - Chases directly
    game->ghosts[0].x = 13.5f;
    game->ghosts[0].y = 11.0f;
    game->ghosts[0].start_x = 13.5f;
    game->ghosts[0].start_y = 11.0f;
    game->ghosts[0].dir = DIR_UP;
    game->ghosts[0].state = GHOST_SCATTER;
    game->ghosts[0].color_r = 255;
    game->ghosts[0].color_g = 0;
    game->ghosts[0].color_b = 0;
    strcpy(game->ghosts[0].name, "Blinky");
    game->ghosts[0].in_house = false;
    game->ghosts[0].eaten = false;
    game->ghosts[0].release_timer = 0;
    
    // Pinky (Pink) - Targets 4 tiles ahead of Pac-Man
    game->ghosts[1].x = 13.5f;
    game->ghosts[1].y = 14.0f;
    game->ghosts[1].start_x = 13.5f;
    game->ghosts[1].start_y = 14.0f;
    game->ghosts[1].dir = DIR_UP;
    game->ghosts[1].state = GHOST_SCATTER;
    game->ghosts[1].color_r = 255;
    game->ghosts[1].color_g = 184;
    game->ghosts[1].color_b = 255;
    strcpy(game->ghosts[1].name, "Pinky");
    game->ghosts[1].in_house = true;
    game->ghosts[1].eaten = false;
    game->ghosts[1].release_timer = 120; // 2 seconds
    
    // Inky (Cyan) - Complex targeting
    game->ghosts[2].x = 12.0f;
    game->ghosts[2].y = 14.0f;
    game->ghosts[2].start_x = 12.0f;
    game->ghosts[2].start_y = 14.0f;
    game->ghosts[2].dir = DIR_UP;
    game->ghosts[2].state = GHOST_SCATTER;
    game->ghosts[2].color_r = 0;
    game->ghosts[2].color_g = 255;
    game->ghosts[2].color_b = 255;
    strcpy(game->ghosts[2].name, "Inky");
    game->ghosts[2].in_house = true;
    game->ghosts[2].eaten = false;
    game->ghosts[2].release_timer = 300; // 5 seconds
    
    // Clyde (Orange) - Alternates between chase and scatter
    game->ghosts[3].x = 15.0f;
    game->ghosts[3].y = 14.0f;
    game->ghosts[3].start_x = 15.0f;
    game->ghosts[3].start_y = 14.0f;
    game->ghosts[3].dir = DIR_UP;
    game->ghosts[3].state = GHOST_SCATTER;
    game->ghosts[3].color_r = 255;
    game->ghosts[3].color_g = 184;
    game->ghosts[3].color_b = 81;
    strcpy(game->ghosts[3].name, "Clyde");
    game->ghosts[3].in_house = true;
    game->ghosts[3].eaten = false;
    game->ghosts[3].release_timer = 480; // 8 seconds
}

Direction get_reverse_direction(Direction dir) {
    switch(dir) {
        case DIR_UP: return DIR_DOWN;
        case DIR_DOWN: return DIR_UP;
        case DIR_LEFT: return DIR_RIGHT;
        case DIR_RIGHT: return DIR_LEFT;
        default: return DIR_NONE;
    }
}

bool can_move(float x, float y, Direction dir) {
    float new_x = x, new_y = y;
    switch(dir) {
        case DIR_UP: new_y -= 0.1f; break;
        case DIR_DOWN: new_y += 0.1f; break;
        case DIR_LEFT: new_x -= 0.1f; break;
        case DIR_RIGHT: new_x += 0.1f; break;
        default: return true;
    }
    
    int grid_x = (int)(new_x + 0.5f);
    int grid_y = (int)(new_y + 0.5f);
    
    // Tunnel wrap
    if (grid_x < 0) grid_x = GRID_WIDTH - 1;
    if (grid_x >= GRID_WIDTH) grid_x = 0;
    
    if (grid_y < 0 || grid_y >= GRID_HEIGHT) return false;
    if (map[grid_y][grid_x] == 1) return false;
    
    return true;
}

void handle_events(Game* game) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT) {
            game->running = false;
        }
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_ESCAPE) {
                game->running = false;
            }
            if (e.key.keysym.sym == SDLK_r && (game->game_over || game->win)) {
                reset_game(game);
            }
        }
    }
    
    // Pac-Man input
    const Uint8* keys = SDL_GetKeyboardState(NULL);
    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) {
        game->pac.next_dir = DIR_UP;
    } else if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) {
        game->pac.next_dir = DIR_DOWN;
    } else if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) {
        game->pac.next_dir = DIR_LEFT;
    } else if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) {
        game->pac.next_dir = DIR_RIGHT;
    }
}

void update(Game* game) {
    if (game->game_over || game->win) return;
    
    game->frame_count++;
    
    // Update ghost timers
    for (int i = 0; i < 4; i++) {
        if (game->ghosts[i].in_house) {
            game->ghosts[i].release_timer--;
            if (game->ghosts[i].release_timer <= 0) {
                game->ghosts[i].in_house = false;
                game->ghosts[i].y = 11.0f; // Exit position
                game->ghosts[i].dir = DIR_LEFT;
                game->ghosts[i].state = game->scatter_mode ? GHOST_SCATTER : GHOST_CHASE;
            }
        }
        
        if (game->ghosts[i].state == GHOST_FRIGHT) {
            game->ghosts[i].frightened_timer--;
            if (game->ghosts[i].frightened_timer <= 0) {
                game->ghosts[i].state = game->scatter_mode ? GHOST_SCATTER : GHOST_CHASE;
            }
        }
    }
    
    // Update frightened mode timer
    if (game->frightened_mode) {
        game->frightened_timer--;
        if (game->frightened_timer <= 0) {
            game->frightened_mode = false;
            for (int i = 0; i < 4; i++) {
                if (game->ghosts[i].state == GHOST_FRIGHT) {
                    game->ghosts[i].state = game->scatter_mode ? GHOST_SCATTER : GHOST_CHASE;
                }
            }
        }
    }
    
    // Update scatter/chase modes
    if (game->scatter_mode) {
        game->scatter_timer--;
        if (game->scatter_timer <= 0) {
            game->scatter_mode = false;
            game->chase_mode = true;
            game->chase_timer = CHASE_DURATION;
            for (int i = 0; i < 4; i++) {
                if (game->ghosts[i].state == GHOST_SCATTER) {
                    game->ghosts[i].state = GHOST_CHASE;
                    game->ghosts[i].dir = get_reverse_direction(game->ghosts[i].dir);
                }
            }
        }
    } else if (game->chase_mode) {
        game->chase_timer--;
        if (game->chase_timer <= 0) {
            game->chase_mode = false;
            game->scatter_mode = true;
            game->scatter_timer = SCATTER_DURATION;
            for (int i = 0; i < 4; i++) {
                if (game->ghosts[i].state == GHOST_CHASE) {
                    game->ghosts[i].state = GHOST_SCATTER;
                    game->ghosts[i].dir = get_reverse_direction(game->ghosts[i].dir);
                }
            }
        }
    }
    
    move_pacman(game);
    move_ghosts(game);
    check_collisions(game);
}

void move_pacman(Game* game) {
    PacMan* pac = &game->pac;
    
    // Try to turn in the desired direction
    if (pac->next_dir != DIR_NONE && can_move(pac->x, pac->y, pac->next_dir)) {
        pac->dir = pac->next_dir;
    }
    
    // Move in current direction
    if (pac->dir != DIR_NONE && can_move(pac->x, pac->y, pac->dir)) {
        switch(pac->dir) {
            case DIR_UP: pac->y -= PAC_SPEED; break;
            case DIR_DOWN: pac->y += PAC_SPEED; break;
            case DIR_LEFT: pac->x -= PAC_SPEED; break;
            case DIR_RIGHT: pac->x += PAC_SPEED; break;
            default: break;
        }
    }
    
    // Tunnel wrap
    if (pac->x < -0.5f) pac->x = GRID_WIDTH - 0.5f;
    if (pac->x > GRID_WIDTH - 0.5f) pac->x = -0.5f;
    
    // Eat dots
    int grid_x = (int)(pac->x + 0.5f);
    int grid_y = (int)(pac->y + 0.5f);
    
    if (grid_x >= 0 && grid_x < GRID_WIDTH && grid_y >= 0 && grid_y < GRID_HEIGHT) {
        if (map[grid_y][grid_x] == 0 || map[grid_y][grid_x] == 2) {
            eat_dot(game, grid_x, grid_y);
        }
    }
    
    // Mouth animation
    pac->mouth_timer++;
    if (pac->mouth_timer > 8) {
        pac->mouth_timer = 0;
        pac->mouth_open = !pac->mouth_open;
    }
}

void move_ghosts(Game* game) {
    for (int i = 0; i < 4; i++) {
        if (game->ghosts[i].in_house) continue;
        move_ghost(game, i);
    }
}

void move_ghost(Game* game, int index) {
    Ghost* ghost = &game->ghosts[index];
    
    // Eaten ghosts move faster back to home
    float speed = GHOST_SPEED;
    if (ghost->state == GHOST_EATEN) {
        speed = GHOST_SPEED * 2.0f;
    } else if (ghost->state == GHOST_FRIGHT) {
        speed = GHOST_FRIGHT_SPEED;
    } else if (ghost->state == GHOST_SCATTER) {
        speed = GHOST_SCATTER_SPEED;
    }
    
    // Move ghost
    switch(ghost->dir) {
        case DIR_UP: ghost->y -= speed; break;
        case DIR_DOWN: ghost->y += speed; break;
        case DIR_LEFT: ghost->x -= speed; break;
        case DIR_RIGHT: ghost->x += speed; break;
        default: break;
    }
    
    // Tunnel wrap
    if (ghost->x < -0.5f) ghost->x = GRID_WIDTH - 0.5f;
    if (ghost->x > GRID_WIDTH - 0.5f) ghost->x = -0.5f;
    
    // Check if at intersection - choose direction
    int grid_x = (int)(ghost->x + 0.5f);
    int grid_y = (int)(ghost->y + 0.5f);
    
    // Check if ghost is at a grid intersection
    float frac_x = ghost->x - floor(ghost->x);
    float frac_y = ghost->y - floor(ghost->y);
    
    if ((frac_x < 0.05f || frac_x > 0.95f) && (frac_y < 0.05f || frac_y > 0.95f)) {
        // At intersection, choose direction
        Direction choices[4];
        int num_choices = 0;
        Direction current_dir = ghost->dir;
        Direction reverse_dir = get_reverse_direction(current_dir);
        
        // Check all directions
        for (int d = 0; d < 4; d++) {
            Direction dir = (Direction)d;
            if (dir == reverse_dir) continue; // Can't reverse
            if (can_move(ghost->x, ghost->y, dir)) {
                choices[num_choices++] = dir;
            }
        }
        
        if (num_choices > 0) {
            // Ghost AI: choose direction based on state
            if (ghost->state == GHOST_EATEN) {
                // Move towards home
                float home_x = 13.5f;
                float home_y = 11.0f;
                float best_dist = 9999;
                Direction best_dir = choices[0];
                
                for (int i = 0; i < num_choices; i++) {
                    float new_x = ghost->x, new_y = ghost->y;
                    switch(choices[i]) {
                        case DIR_UP: new_y -= 1; break;
                        case DIR_DOWN: new_y += 1; break;
                        case DIR_LEFT: new_x -= 1; break;
                        case DIR_RIGHT: new_x += 1; break;
                        default: break;
                    }
                    float dist = distance(new_x, new_y, home_x, home_y);
                    if (dist < best_dist) {
                        best_dist = dist;
                        best_dir = choices[i];
                    }
                }
                ghost->dir = best_dir;
            } else if (ghost->state == GHOST_FRIGHT) {
                // Move randomly in frightened mode
                ghost->dir = choices[rand() % num_choices];
            } else {
                // Chase or scatter mode
                // Get target position
                float target_x, target_y;
                
                if (ghost->state == GHOST_SCATTER) {
                    // Scatter corners
                    switch(index) {
                        case 0: target_x = 1; target_y = 1; break; // Blinky - top-left
                        case 1: target_x = 26; target_y = 1; break; // Pinky - top-right
                        case 2: target_x = 1; target_y = 26; break; // Inky - bottom-left
                        case 3: target_x = 26; target_y = 26; break; // Clyde - bottom-right
                    }
                } else {
                    // Chase mode - target Pac-Man
                    target_x = game->pac.x;
                    target_y = game->pac.y;
                    
                    // Different ghost behaviors
                    switch(index) {
                        case 0: // Blinky - targets Pac-Man directly
                            break;
                        case 1: // Pinky - targets 4 tiles ahead
                            switch(game->pac.dir) {
                                case DIR_UP: target_y -= 4; break;
                                case DIR_DOWN: target_y += 4; break;
                                case DIR_LEFT: target_x -= 4; break;
                                case DIR_RIGHT: target_x += 4; break;
                                default: break;
                            }
                            break;
                        case 2: // Inky - complex targeting
                            // Target is 2 tiles ahead of Pac-Man
                            float ahead_x = game->pac.x;
                            float ahead_y = game->pac.y;
                            switch(game->pac.dir) {
                                case DIR_UP: ahead_y -= 2; break;
                                case DIR_DOWN: ahead_y += 2; break;
                                case DIR_LEFT: ahead_x -= 2; break;
                                case DIR_RIGHT: ahead_x += 2; break;
                                default: break;
                            }
                            // Then vector from Blinky to that point, doubled
                            target_x = 2 * ahead_x - game->ghosts[0].x;
                            target_y = 2 * ahead_y - game->ghosts[0].y;
                            break;
                        case 3: // Clyde - alternates based on distance
                            if (distance(ghost->x, ghost->y, game->pac.x, game->pac.y) < 8) {
                                // Too close - scatter
                                target_x = 1;
                                target_y = 26;
                            }
                            break;
                    }
                }
                
                // Choose direction closest to target
                float best_dist = 9999;
                Direction best_dir = choices[0];
                
                for (int i = 0; i < num_choices; i++) {
                    float new_x = ghost->x, new_y = ghost->y;
                    switch(choices[i]) {
                        case DIR_UP: new_y -= 1; break;
                        case DIR_DOWN: new_y += 1; break;
                        case DIR_LEFT: new_x -= 1; break;
                        case DIR_RIGHT: new_x += 1; break;
                        default: break;
                    }
                    float dist = distance(new_x, new_y, target_x, target_y);
                    if (dist < best_dist) {
                        best_dist = dist;
                        best_dir = choices[i];
                    }
                }
                ghost->dir = best_dir;
            }
        }
    }
}

void check_collisions(Game* game) {
    // Check Pac-Man vs ghosts
    for (int i = 0; i < 4; i++) {
        if (game->ghosts[i].in_house || game->ghosts[i].state == GHOST_EATEN) continue;
        
        float dist = distance(game->pac.x, game->pac.y, 
                             game->ghosts[i].x, game->ghosts[i].y);
        
        if (dist < 0.8f) {
            if (game->ghosts[i].state == GHOST_FRIGHT) {
                // Eat the ghost!
                eat_ghost(game, i);
            } else {
                // Pac-Man dies
                game->lives--;
                if (game->lives <= 0) {
                    game->game_over = true;
                } else {
                    reset_level(game);
                }
                return;
            }
        }
    }
}

void eat_dot(Game* game, int x, int y) {
    if (map[y][x] == 0) {
        game->score += 10;
        map[y][x] = 3; // Empty
        game->dots_remaining--;
    } else if (map[y][x] == 2) {
        game->score += 50;
        map[y][x] = 3; // Empty
        game->dots_remaining--;
        
        // Enter frightened mode
        game->frightened_mode = true;
        game->frightened_timer = FRIGHT_DURATION;
        for (int i = 0; i < 4; i++) {
            if (!game->ghosts[i].in_house && game->ghosts[i].state != GHOST_EATEN) {
                game->ghosts[i].state = GHOST_FRIGHT;
                game->ghosts[i].frightened_timer = FRIGHT_DURATION;
                game->ghosts[i].dir = get_reverse_direction(game->ghosts[i].dir);
            }
        }
    }
    
    // Check win condition
    if (game->dots_remaining == 0) {
        game->win = true;
    }
}

void eat_ghost(Game* game, int index) {
    game->score += 200 * (int)pow(2, index);
    game->ghosts[index].state = GHOST_EATEN;
    game->ghosts[index].x = 13.5f;
    game->ghosts[index].y = 11.0f;
    game->ghosts[index].dir = DIR_UP;
}

void render(Game* game) {
    SDL_SetRenderDrawColor(game->renderer, COLOR_BLACK);
    SDL_RenderClear(game->renderer);
    
    draw_map(game);
    
    // Draw ghost house
    draw_ghost_house(game);
    
    // Draw ghosts
    for (int i = 0; i < 4; i++) {
        if (!game->ghosts[i].in_house) {
            draw_ghost(game, &game->ghosts[i]);
        }
    }
    
    // Draw Pac-Man
    draw_pacman(game);
    
    // Draw HUD
    draw_hud(game);
    
    // Game over / Win screen
    if (game->game_over) {
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
        // Draw "GAME OVER" text (simple rectangles)
        // In a real implementation, use SDL_ttf
        SDL_Rect rect = {SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2 - 20, 200, 40};
        SDL_RenderDrawRect(game->renderer, &rect);
    } else if (game->win) {
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 0, 255);
        SDL_Rect rect = {SCREEN_WIDTH/2 - 100, SCREEN_HEIGHT/2 - 20, 200, 40};
        SDL_RenderDrawRect(game->renderer, &rect);
    }
    
    SDL_RenderPresent(game->renderer);
}

void draw_map(Game* game) {
    for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
            int tile = map[y][x];
            int screen_x = x * TILE_SIZE;
            int screen_y = y * TILE_SIZE;
            
            if (tile == 1) { // Wall
                SDL_SetRenderDrawColor(game->renderer, 33, 33, 222, 255);
                SDL_Rect rect = {screen_x, screen_y, TILE_SIZE, TILE_SIZE};
                SDL_RenderFillRect(game->renderer, &rect);
                
                // Add wall outline
                SDL_SetRenderDrawColor(game->renderer, 50, 50, 255, 255);
                SDL_RenderDrawRect(game->renderer, &rect);
            } else if (tile == 0) { // Dot
                SDL_SetRenderDrawColor(game->renderer, 255, 184, 174, 255);
                SDL_Rect rect = {screen_x + TILE_SIZE/2 - 2, screen_y + TILE_SIZE/2 - 2, 4, 4};
                SDL_RenderFillRect(game->renderer, &rect);
            } else if (tile == 2) { // Power pellet
                SDL_SetRenderDrawColor(game->renderer, 255, 184, 174, 255);
                SDL_Rect rect = {screen_x + 2, screen_y + 2, TILE_SIZE - 4, TILE_SIZE - 4};
                SDL_RenderFillRect(game->renderer, &rect);
            }
        }
    }
}

void draw_ghost_house(Game* game) {
    // Draw ghost house walls (gray)
    SDL_SetRenderDrawColor(game->renderer, 100, 100, 100, 255);
    
    // Ghost house is in the center
    for (int y = 11; y <= 16; y++) {
        for (int x = 11; x <= 16; x++) {
            if (map[y][x] == 4) {
                SDL_Rect rect = {x * TILE_SIZE, y * TILE_SIZE, TILE_SIZE, TILE_SIZE};
                SDL_RenderFillRect(game->renderer, &rect);
            }
        }
    }
    
    // Draw ghost house door
    SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
    SDL_Rect door = {13 * TILE_SIZE + 4, 15 * TILE_SIZE, TILE_SIZE * 2 - 8, TILE_SIZE / 2};
    SDL_RenderFillRect(game->renderer, &door);
}

void draw_pacman(Game* game) {
    int x = (int)(game->pac.x * TILE_SIZE);
    int y = (int)(game->pac.y * TILE_SIZE);
    int size = TILE_SIZE / 2;
    
    SDL_SetRenderDrawColor(game->renderer, 255, 255, 0, 255);
    
    // Pac-Man is drawn as a circle with a mouth
    // For simplicity, we'll draw a circle with a triangle cut out
    // This is a simplified version - real Pac-Man is more complex
    
    // Draw Pac-Man as a circle (simplified)
    for (int i = 0; i < 360; i += 10) {
        if (game->pac.mouth_open) {
            // Mouth open - draw arc based on direction
            int start_angle, end_angle;
            switch(game->pac.dir) {
                case DIR_UP: start_angle = 45; end_angle = 315; break;
                case DIR_DOWN: start_angle = 135; end_angle = 225; break;
                case DIR_LEFT: start_angle = 90; end_angle = 270; break;
                case DIR_RIGHT: start_angle = 0; end_angle = 180; break;
                default: start_angle = 0; end_angle = 180; break;
            }
            
            if (i >= start_angle && i <= end_angle) {
                int px = x + size + size * cos(i * 3.14159 / 180);
                int py = y + size + size * sin(i * 3.14159 / 180);
                SDL_RenderDrawPoint(game->renderer, px, py);
            }
        } else {
            // Mouth closed - full circle
            int px = x + size + size * cos(i * 3.14159 / 180);
            int py = y + size + size * sin(i * 3.14159 / 180);
            SDL_RenderDrawPoint(game->renderer, px, py);
        }
    }
    
    // Fill in the center
    SDL_Rect rect = {x + size - 4, y + size - 4, 8, 8};
    SDL_RenderFillRect(game->renderer, &rect);
}

void draw_ghost(Game* game, Ghost* ghost) {
    int x = (int)(ghost->x * TILE_SIZE);
    int y = (int)(ghost->y * TILE_SIZE);
    int size = TILE_SIZE / 2;
    
    // Ghost color
    if (ghost->state == GHOST_FRIGHT) {
        // Flashing blue/white
        if ((game->frame_count / 20) % 2 == 0) {
            SDL_SetRenderDrawColor(game->renderer, 0, 0, 255, 255);
        } else {
            SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
        }
    } else if (ghost->state == GHOST_EATEN) {
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
    } else {
        SDL_SetRenderDrawColor(game->renderer, ghost->color_r, ghost->color_g, ghost->color_b, 255);
    }
    
    // Draw ghost body (simplified)
    // Top half: circle
    for (int i = 0; i < 180; i += 10) {
        int px = x + size + size * cos(i * 3.14159 / 180);
        int py = y + size + size * sin(i * 3.14159 / 180);
        SDL_RenderDrawPoint(game->renderer, px, py);
    }
    
    // Bottom half: rectangle with wavy bottom
    SDL_Rect rect = {x, y + size, TILE_SIZE, size};
    SDL_RenderFillRect(game->renderer, &rect);
    
    // Draw wavy bottom
    for (int i = 0; i < TILE_SIZE; i += 4) {
        int wave_y = y + TILE_SIZE - 2 + (i % 8 < 4 ? 0 : 4);
        SDL_Rect wave_rect = {x + i, wave_y, 4, 2};
        SDL_RenderFillRect(game->renderer, &wave_rect);
    }
    
    // Draw eyes
    if (ghost->state != GHOST_EATEN) {
        // White eyes
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
        SDL_Rect eye1 = {x + 4, y + 4, 6, 8};
        SDL_Rect eye2 = {x + TILE_SIZE - 10, y + 4, 6, 8};
        SDL_RenderFillRect(game->renderer, &eye1);
        SDL_RenderFillRect(game->renderer, &eye2);
        
        // Blue pupils (look in direction)
        SDL_SetRenderDrawColor(game->renderer, 0, 0, 255, 255);
        int pupil_offset = 0;
        switch(ghost->dir) {
            case DIR_UP: pupil_offset = 0; break;
            case DIR_DOWN: pupil_offset = 2; break;
            case DIR_LEFT: pupil_offset = -2; break;
            case DIR_RIGHT: pupil_offset = 2; break;
            default: break;
        }
        SDL_Rect pupil1 = {x + 6 + pupil_offset, y + 6, 2, 4};
        SDL_Rect pupil2 = {x + TILE_SIZE - 8 + pupil_offset, y + 6, 2, 4};
        SDL_RenderFillRect(game->renderer, &pupil1);
        SDL_RenderFillRect(game->renderer, &pupil2);
    }
}

void draw_hud(Game* game) {
    // Score
    SDL_SetRenderDrawColor(game->renderer, 255, 255, 255, 255);
    char score_text[50];
    snprintf(score_text, sizeof(score_text), "Score: %d", game->score);
    
    // Lives (draw Pac-Man icons)
    for (int i = 0; i < game->lives; i++) {
        int x = 20 + i * 25;
        int y = GRID_HEIGHT * TILE_SIZE + 10;
        SDL_SetRenderDrawColor(game->renderer, 255, 255, 0, 255);
        SDL_Rect rect = {x, y, 16, 16};
        SDL_RenderFillRect(game->renderer, &rect);
    }
    
    // Level
    snprintf(score_text, sizeof(score_text), "Level: %d", game->level);
}

int count_dots() {
    int count = 0;
    for (int y = 0; y < GRID_HEIGHT; y++) {
        for (int x = 0; x < GRID_WIDTH; x++) {
            if (map[y][x] == 0 || map[y][x] == 2) count++;
        }
    }
    return count;
}
