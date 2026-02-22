#include "jeu_de_la_vie.h"

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <time.h>
#include <pthread.h>
#include <stdio.h>

#define WIDTH  1600
#define HEIGHT 1200
#define GRID_SIZE 500
#define CELL_SIZE (WIDTH / GRID_SIZE)
#define NBCORE 8

float zoom = 1.0f;
int offset_x = 0, offset_y = 0;
int last_mouse_x = 0, last_mouse_y = 0;
bool is_dragging = false;
bool need_redraw = true;
SDL_TimerID timer_id = 0;
Uint32 timer_interval = 1000;
unsigned int grille_out = 0;
bool grid1[GRID_SIZE][GRID_SIZE] = {false};
bool grid2[GRID_SIZE][GRID_SIZE] = {false};
bool (*grilles[])[GRID_SIZE][GRID_SIZE] = {&grid1, &grid2};
bool simu_en_cours = false;
bool rendering = false;


clock_t debut, fin;

pthread_t threads[NBCORE];


void draw_grid(SDL_Renderer *renderer);
void init_grid();
void set_timer(Uint32 new_interval, SDL_Renderer *renderer);
void evoluer();

Uint32 update_grid(Uint32 interval, SDL_Renderer *renderer) {
    SDL_Event event;
    SDL_UserEvent userevent;

    evoluer();
    draw_grid(renderer);

    // Envoyer un événement personnalisé pour déclencher un redessin
    userevent.type = SDL_USEREVENT;
    userevent.code = 0;
    userevent.data1 = NULL;
    userevent.data2 = NULL;

    event.type = SDL_USEREVENT;
    event.user = userevent;

    SDL_PushEvent(&event);

    // Retourner 0 pour ne pas relancer le timer (ou interval pour le relancer)
    return interval;
}


void init_grid() {
    // Initialisation aléatoire de la grille
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            (*grilles[grille_out])[i][j] = (rand() % 8) == 0;
        }
    }
}

bool lire_cellule(int i, int j, uint8_t grille[GRID_SIZE][GRID_SIZE]) {
    uint8_t pack = grille[i][j / 8];
    uint8_t adresse_cellule = j % 8;
    bool cellule = (pack >> adresse_cellule) & 0x1; 
    return cellule;
}
/*
void ecrire_cellule(bool val, int i, int j, uint8_t grille[GRID_SIZE][GRID_SIZE]) {
    // FINIR
    uint8_t adresse_cellule = j % 8;
    uint8_t masque = adresse_cellule &
    uint8_t pack = val << adresse_cellule;
    uint8_t temp = grille[i][j / 8];

}
*/

void test() {
    static int nb = 0;
    memset((*grilles[grille_out]), 0, GRID_SIZE*GRID_SIZE*sizeof(bool));
    for(int i=0 ; i<nb ; i++) {
        for(int j=0 ; j<GRID_SIZE ; j++)
            (*grilles[grille_out])[i][j] = true; 
    }
    nb++;
}


void draw_grid(SDL_Renderer *renderer) {
    if(rendering) { // on prépare déjà un rafraîchissement
        return;
    }
    rendering = true;

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);

    int cell_size = (int)(zoom * (float)WIDTH / GRID_SIZE);

    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            SDL_Rect rect = {
                j * cell_size - offset_x,
                i * cell_size - offset_y,
                (int)(cell_size * 0.95), // Légère marge pour voir les lignes
                (int)(cell_size * 0.95)
            };
            if ((*grilles[grille_out])[i][j]) {
                SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
            } else {
                SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
            }
            SDL_RenderFillRect(renderer, &rect);
        }
    }
    
    SDL_RenderPresent(renderer);

    rendering = false;
}

void evoluer_multithread() {
    unsigned int grille_in = grille_out;
    grille_out = 1 - grille_out;
    int truc = grille_out;

    for(int i=0 ; i<NBCORE ; i++) {
        pthread_create(&threads[i], NULL, evoluer, (void*) {i, grille_in});
    }
    for(int i=0 ; i<NBCORE ; i++) {
        pthread_join(threads[i], NULL);
    }
}

void evoluer_parallel(int indice, int grille_in) {
    const int taille_ligne = GRID_SIZE / NBCORE;
    const int ligne_debut = indice * taille_ligne;
    const int ligne_fin = ligne_debut + taille_ligne;

    for(int ligne=ligne_debut ; ligne<ligne_fin ; ligne++) {
        for(int colonne=0 ; colonne<GRID_SIZE ; colonne++) {

            bool cellule = (*grilles[grille_in])[ligne][colonne];
            int nombre_voisins_vivants = 0;
            
            if(ligne > 0 && colonne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne-1][colonne-1];
            }
            if(ligne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne-1][colonne];
            }
            if(colonne < GRID_SIZE-1 && ligne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne-1][colonne+1];
            }
            if(colonne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne][colonne-1];
            }
            if(colonne < GRID_SIZE-1) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne][colonne+1];
            }
            if(ligne < GRID_SIZE-1 && colonne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne+1][colonne-1];
            }
            if(ligne < GRID_SIZE-1) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne+1][colonne];
            }
            if(ligne < GRID_SIZE-1 && colonne < GRID_SIZE-1) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne+1][colonne+1];
            }

            if(cellule) { // cellule vivante
                if(!(nombre_voisins_vivants == 2 || nombre_voisins_vivants == 3)) {
                    // morte
                    (*grilles[grille_out])[ligne][colonne] = false;
                }
                else {
                    (*grilles[grille_out])[ligne][colonne] = true;
                }
            }
            else {
                if(nombre_voisins_vivants == 3) {
                    (*grilles[grille_out])[ligne][colonne] = true;
                } 
                else {
                    (*grilles[grille_out])[ligne][colonne] = false;
                }
            }
        }
    }
}

void evoluer() {
    unsigned int grille_in = grille_out;
    grille_out = 1 - grille_out;
    int truc = grille_out;

    for(int ligne=0 ; ligne<GRID_SIZE ; ligne++) {
        for(int colonne=0 ; colonne<GRID_SIZE ; colonne++) {

            bool cellule = (*grilles[grille_in])[ligne][colonne];
            int nombre_voisins_vivants = 0;
            
            if(ligne > 0 && colonne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne-1][colonne-1];
            }
            if(ligne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne-1][colonne];
            }
            if(colonne < GRID_SIZE-1 && ligne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne-1][colonne+1];
            }
            if(colonne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne][colonne-1];
            }
            if(colonne < GRID_SIZE-1) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne][colonne+1];
            }
            if(ligne < GRID_SIZE-1 && colonne > 0) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne+1][colonne-1];
            }
            if(ligne < GRID_SIZE-1) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne+1][colonne];
            }
            if(ligne < GRID_SIZE-1 && colonne < GRID_SIZE-1) {
                nombre_voisins_vivants += (*grilles[grille_in])[ligne+1][colonne+1];
            }

            if(cellule) { // cellule vivante
                if(!(nombre_voisins_vivants == 2 || nombre_voisins_vivants == 3)) {
                    // morte
                    (*grilles[grille_out])[ligne][colonne] = false;
                }
                else {
                    (*grilles[grille_out])[ligne][colonne] = true;
                }
            }
            else {
                if(nombre_voisins_vivants == 3) {
                    (*grilles[grille_out])[ligne][colonne] = true;
                } 
                else {
                    (*grilles[grille_out])[ligne][colonne] = false;
                }
            }
        }
    }
}

void set_timer(Uint32 new_interval, SDL_Renderer *renderer) {
    if (timer_id) {
        SDL_RemoveTimer(timer_id); // Supprimer l'ancien timer
    }
    timer_id = SDL_AddTimer(new_interval, update_grid, renderer); // Créer un nouveau timer
    if (timer_id == 0) {
        printf("Erreur : impossible de recréer le timer (%s)\n", SDL_GetError());
    }
}


int main(int argc, char *argv[]) {
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
    SDL_Window *window = SDL_CreateWindow("Grille avec Timer",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    init_grid();

    //set_timer(timer_interval, renderer);

    bool running = true;
    SDL_Event event;
    float nb;
    while (running) {
        // Attendre un événement (économise le CPU)
        SDL_WaitEvent(&event);
        debut = clock();
        // printf("durée du printf : %f us \n", nb);
        fin = clock();
        nb = (float)(fin - debut) * 1000000 / CLOCKS_PER_SEC;

        // Traitement des événements
        if (event.type == SDL_QUIT) {
            running = false;
        }
        else if (event.type == SDL_MOUSEWHEEL) {
            if (event.wheel.y > 0) {
                zoom *= 1.1f;
                need_redraw = true;
            } else if (event.wheel.y < 0) {
                zoom /= 1.1f;
                if (zoom < 0.1f) zoom = 0.1f;
                need_redraw = true;
            }
        }
        else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_RIGHT) {
            is_dragging = true;
            last_mouse_x = event.button.x;
            last_mouse_y = event.button.y;
        }
        else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_RIGHT) {
            is_dragging = false;
        }
        else if (event.type == SDL_MOUSEMOTION && is_dragging) {
            offset_x -= event.motion.x - last_mouse_x;
            offset_y -= event.motion.y - last_mouse_y;
            last_mouse_x = event.motion.x;
            last_mouse_y = event.motion.y;
            need_redraw = true;
        }
        // Gestion de l'événement personnalisé du timer
        else if (event.type == SDL_USEREVENT && event.user.code == 0) {
            need_redraw = true; // Mettre à jour l'affichage si nécessaire
        }
         else if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_RIGHT) {
                timer_interval /= 2; // Diviser par 2
                if (timer_interval < 5) timer_interval = 5; // Limite minimale pour éviter les valeurs trop petites
                set_timer(timer_interval, renderer);
            }
            else if (event.key.keysym.sym == SDLK_LEFT) {
                timer_interval *= 2; // Multiplier par 2
                set_timer(timer_interval, renderer);
            }
            else if(event.key.keysym.sym == SDLK_SPACE) {
                if(simu_en_cours) {
                    // on supprime le timer pour arrêter momentanément la simulation
                    SDL_RemoveTimer(timer_id);
                }
                else {
                    // on redémarre
                    set_timer(timer_interval, renderer);
                }
                simu_en_cours = !simu_en_cours;
            }
        }

        // Redessiner uniquement si nécessaire
        if (need_redraw) {
            draw_grid(renderer);
        }
    }

    // Supprimer le timer à la fin
    if (timer_id) {
        SDL_RemoveTimer(timer_id);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
