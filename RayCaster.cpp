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
    float speed;
};

struct Ray {
    float Dir_x;    // Direction du rayon
    float Dir_y;    // Direction du rayon
    float Plane_x;  // Plan de la caméra
    float Plane_y;  // Plan de la caméra
};

void handle_events(bool& running, Player& player, SDL_Window* window2d, const std::vector<int>& map, int largeur_map, int hauteur_map, int largeur, int hauteur) {
    SDL_Event event;
    // Récupérer la position de la souris   
    float souris_x, souris_y;
    SDL_GetMouseState(&souris_x, &souris_y);
    double angle = std::atan2(souris_y - player.y, souris_x - player.x);
    while (SDL_PollEvent(&event)) {

            if (event.type == SDL_EVENT_QUIT ||
                event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                running = false;
                }

            if (event.type == SDL_EVENT_MOUSE_MOTION &&
            event.motion.windowID == SDL_GetWindowID(window2d)) {
            souris_x = event.motion.x;
            souris_y = event.motion.y;
        }

            if (event.type == SDL_EVENT_KEY_DOWN){
                switch (event.key.key) {
                    case SDLK_ESCAPE:
                        running = false;
                        break;
                    case SDLK_UP: {
                        float new_x1 = player.x + player.speed * std::cos(angle);
                        float new_y1 = player.y + player.speed * std::sin(angle);
                        if (!collision(new_x1, new_y1, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.x = new_x1;
                            player.y = new_y1;
                        }
                        break;
                    }
                    case SDLK_DOWN: {
                        float new_x2 = player.x - player.speed * std::cos(angle);
                        float new_y2 = player.y - player.speed * std::sin(angle);
                        if (!collision(new_x2, new_y2, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.x = new_x2;
                            player.y = new_y2;
                        }
                        break;
                    }
                    case SDLK_LEFT: {
                        float new_x3 = player.x - player.speed * std::sin(angle);
                        float new_y3 = player.y + player.speed * std::cos(angle);
                        if (!collision(new_x3, new_y3, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.x = new_x3;
                            player.y = new_y3;
                        }
                        break; }
                    case SDLK_RIGHT: { 
                        float new_x4 = player.x + player.speed * std::sin(angle);
                        float new_y4 = player.y - player.speed * std::cos(angle);
                        if (!collision(new_x4, new_y4, map, largeur_map, hauteur_map, largeur, hauteur)) {
                            player.x = new_x4;
                            player.y = new_y4;
                        }
                        break; 
                    }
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
    player.x = 80; //Position du joueur dans la minimap
    player.y = 80; //Position du joueur dans la minimap
    player.radius = 10;
    player.speed = 5;

    //Rayon de vision du joueur
    Ray ray{1.0f, 0.0f, 0.0f, 0.66f};
    
    fill_circle(pixels, largeur, hauteur, player.x, player.y, player.radius, 0xFF00FF00); //Joueur vert

    // Initialiser SDL
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << SDL_GetError() << '\n';
        return 1;
    }

    
    // Créer la fenêtre et le renderer
    SDL_Window* window2d = nullptr; //pointer vers la fenêtre SDL minimap
    SDL_Renderer* renderer2d = nullptr; //pointer vers le renderer SDL minimap
    SDL_Window* window3d = nullptr; //pointer vers la fenêtre SDL 3D
    SDL_Renderer* renderer3d = nullptr; //pointer vers le renderer SDL 3D

    if (!SDL_CreateWindowAndRenderer(
            "RayCaster",
            largeur, hauteur, 0,
            &window2d, &renderer2d)) {
        std::cerr << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }

    if (!SDL_CreateWindowAndRenderer(
            "RayCaster 3D",
            largeur3d, hauteur3d, 0,
            &window3d, &renderer3d)) {
        std::cerr << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer2d);
        SDL_DestroyWindow(window2d);
        SDL_Quit();
        return 1;
    }

    // Créer une texture
    SDL_Texture* texture = SDL_CreateTexture(
        renderer2d,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        largeur, hauteur
    );

    SDL_Texture* texture3d = SDL_CreateTexture(
        renderer3d,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        largeur3d, hauteur3d
    );

    if (!texture) {
        std::cerr << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer2d);
        SDL_DestroyWindow(window2d);
        SDL_Quit();
        return 1;
    }

    if (!texture3d) {
        std::cerr << SDL_GetError() << '\n';
        SDL_DestroyRenderer(renderer2d);
        SDL_DestroyWindow(window2d);
        SDL_DestroyWindow(window3d);
        SDL_DestroyRenderer(renderer3d);
        SDL_Quit();

    }

    bool running = true;
    SDL_Event event;

    while (running) {

        handle_events(running, player, window2d,
              map, largeur_map, hauteur_map,
              largeur, hauteur);
        draw_map(pixels, map, largeur, hauteur,
         largeur_map, hauteur_map);

        pixels_3d.assign(largeur3d * hauteur3d, 0xFF000000); //On réinitialise l'affichage 3D à chaque frame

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
            double perpWallDist; //Disance perpendiculaire au mur 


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
                if (sideDistX < sideDistY) {
                    sideDistX += deltaDistX;
                    mapX += stepX;
                    side = 0;
                }
                else {
                    sideDistY += deltaDistY;
                    mapY += stepY;
                    side = 1;
                };
                if (mapX < 0 || mapX >= largeur_map ||
                    mapY < 0 || mapY >= hauteur_map) {
                    hit = true; // on traite la sortie de carte comme un mur
                    break;
        };
                if (map[conversion(mapX, mapY, largeur_map, hauteur_map)] > 0) {
                    hit = true;
}
            }

            if (side == 0) {
                perpWallDist = (sideDistX - deltaDistX); //On a avancé dans le mur
            }
            else {
                perpWallDist = (sideDistY - deltaDistY);
            };

            int lineHeight = (int)(hauteur3d / perpWallDist); //Hauteur du mur à dessiner
            int drawStart = -lineHeight / 2 + hauteur3d / 2; //Position du mur à dessiner
            int drawEnd = lineHeight / 2 + hauteur3d / 2;
            drawStart = std::max(drawStart, 0);
            drawEnd = std::min(drawEnd, hauteur3d - 1);
            if (drawStart >= hauteur3d || drawEnd < 0) {
                continue; // Si le mur est hors de l'écran, on ne le dessine pas
            }
            uint32_t color = (side == 1) ? 0xFF00FF00 : 0xFF008000; //Couleur du mur selon la face touchée
            verLine(pixels_3d, largeur3d, hauteur3d, x, drawStart, drawEnd, color); //Dessiner le mur
        }

        
        fill_circle(pixels, largeur, hauteur, player.x, player.y, player.radius, 0xFF00FF00);

        SDL_UpdateTexture(
            texture, nullptr,
            pixels.data(),
            largeur * sizeof(uint32_t)
        );

        SDL_UpdateTexture(
            texture3d, nullptr,
            pixels_3d.data(),
            largeur3d * sizeof(uint32_t)
        );
        SDL_RenderClear(renderer3d);
        SDL_RenderTexture(renderer3d, texture3d, nullptr, nullptr);
        SDL_RenderPresent(renderer3d);

        SDL_RenderClear(renderer2d);
        SDL_RenderTexture(renderer2d, texture, nullptr, nullptr);
        SDL_RenderPresent(renderer2d);
        SDL_Delay(1);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer2d);
    SDL_DestroyWindow(window2d);

    SDL_DestroyTexture(texture3d);
    SDL_DestroyRenderer(renderer3d);
    SDL_DestroyWindow(window3d);
    SDL_Quit();

    return 0;
}
