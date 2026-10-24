#include <iostream>
#include <vector>
#include <cstdint>
#include <cmath>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "utils.cpp"


struct Player {
    int x;
    int y;
    int radius;
};

struct Ray {
    float Dir_x;    // Direction du rayon
    float Dir_y;    // Direction du rayon
    float Plane_x;  // Plan de la caméra
    float Plane_y;  // Plan de la caméra
};


void handle_events(bool& running, Player& player, const std::vector<int>& map, int largeur_map, int hauteur_map, int largeur, int hauteur) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {

            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }

            if (event.type == SDL_EVENT_KEY_DOWN){
                switch (event.key.key) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_UP:
                    // Vérifier si le joueur peut se déplacer vers le haut
                        if (!collision(player.x, player.y - 5, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.y -= 5;
                        }
                        break;
                    case SDLK_DOWN:
                        if (!collision(player.x, player.y + 5, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.y += 5;
                        }
                        break;
                    case SDLK_LEFT:
                        if (!collision(player.x - 5, player.y, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.x -= 5;
                        }
                        break;
                    case SDLK_RIGHT:
                        if (!collision(player.x + 5, player.y, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.x += 5;
                        }
                        break;
                }
            }
        }

    }


int main(int argc, char* argv[]) {
    int largeur = 400;
    int hauteur = 300;
    int largeur3d = 800;
    int hauteur3d = 600;
    std::vector<int> map = {
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
        1, 0, 0, 1, 1, 1, 1, 0, 0, 1,
        1, 0, 1, 0, 0, 0, 0, 1, 0, 1,
        1, 0, 1, 0, 0, 1, 0, 1, 0, 1,
        1, 0, 0, 0, 0, 0, 0, 1, 0, 1,
        1, 0, 1, 1, 1, 0, 1, 1 ,0 ,1,
        1 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,0 ,1,
        1 ,1 ,1 ,1 ,1 ,1 ,1 ,1 ,1 ,1
    };
    int largeur_map = 10;
    int hauteur_map = 9;

    std::vector<uint32_t> pixels(
        largeur * hauteur, 0xFF000000
    ); //Minimap

    std::vector<uint32_t> pixels_3d(
        largeur3d * hauteur3d, 0xFF000000
    ); //affichage 3D

    // Dessiner la carte dans la minimap
    draw_map(pixels, map, largeur, hauteur, largeur_map, hauteur_map);

    // Position du joueur
    Player player;
    player.x = 100; //Position du joueur dans la minimap
    player.y = 100; //Position du joueur dans la minimap
    player.radius = 10;
    

    //Rayon de vision du joueur
    Ray ray;
    
    fill_circle(pixels, largeur, hauteur, player.x, player.y, player.radius, 0xFF00FF00); //Joueur vert

    // Initialiser SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << SDL_GetError() << '\n';
        return 1;
    }

    
    // Créer la fenêtre et le renderer
    SDL_Window* window = nullptr; //pointer vers la fenêtre SDL
    SDL_Renderer* renderer = nullptr; //pointer vers le renderer SDL

    if (!SDL_CreateWindowAndRenderer(
            "RayCaster",
            largeur, hauteur, 0,
            &window, &renderer)) {
        std::cerr << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }

    // Créer une texture
    SDL_Texture* texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        largeur, hauteur
    );

    if (!texture) {
        std::cerr << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    bool running = true;
    SDL_Event event;

    while (running) {

        handle_events(running, player, map, largeur_map, hauteur_map, largeur, hauteur);
        
        draw_map(pixels, map, largeur, hauteur, largeur_map, hauteur_map);
        SDL_PumpEvents();

        //On dessine une ligne de direction pointant vers la souris
        float souris_x, souris_y;
        SDL_GetMouseState(&souris_x, &souris_y);
        double dx = souris_x - player.x;
        double dy = souris_y - player.y;
        double norme = std::sqrt(dx * dx + dy * dy);
        
        if (norme > 0) {
            ray.Dir_x = dx / norme;
            ray.Dir_y = dy / norme;
        } ; // Normalisation du vecteur de direction du joueur (important)
        
        // Direction du rayon vers la souris normalisée
        ray.Plane_x = -ray.Dir_y * 0.66; // Plan de la caméra
        ray.Plane_y = ray.Dir_x * 0.66; // Plan de la caméra
        double posX = (player.x / double(largeur)) * largeur_map; // Position du joueur dans la map
        double posY = (player.y / double(hauteur)) * hauteur_map; // Position du joueur dans la map
        
        for (int x = 0; x < largeur3d; x++) {
            double cameraX = 2 * x / double(largeur3d) - 1; // conversion en coordonées caméra

            // Calcul de la direction du rayon
            double rayDirX = ray.Dir_x + ray.Plane_x * cameraX; // direction du rayon
            double rayDirY = ray.Dir_y + ray.Plane_y * cameraX; // direction du rayon

            //Dans quelle case on se trouve
            int mapX = int(posX);
            int mapY = int(posY);

            int stepX; //Dans quel sens on se déplace
            int stepY; //Dans quel sens on se déplace

            double sideDistX; //Longueur du rayon entre deux colonnes
            double sideDistY; // Longueur du rayon entre deux lignes


            // Pour plus d'info sur la géométrie, lire le ReadMe.md du projet
            double deltaDistX = (rayDirX == 0) ? 1e30 : std::abs(1 / rayDirX); // Longueur du rayon entre deux colonnes
            double deltaDistY = (rayDirY == 0) ? 1e30 : std::abs(1 / rayDirY); // Longueur du rayon entre deux lignes
            double perpWallDist;


            if (rayDirX < 0){
                stepX = -1;
                sideDistX = (posX - mapX) * deltaDistX;
                }
            else {
                stepX = 1;
                sideDistX = (mapX + 1.0 - posX) * deltaDistX;
            }
            if (rayDirY < 0) {
                stepY = -1;
                sideDistY = (posY - mapY) * deltaDistY;
                }
            else {
                stepY = 1;
                sideDistY = (mapY + 1.0 - posY) * deltaDistY;
            };

            bool hit = false; // variable pour savoir si le rayon a touché un mur
            int side;

            while (!hit) {
                //
            }


        }

        
        
        fill_circle(pixels, largeur, hauteur, player.x, player.y, player.radius, 0xFF00FF00);

        SDL_UpdateTexture(
            texture, nullptr,
            pixels.data(),
            largeur * sizeof(uint32_t)
        );

        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
