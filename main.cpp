#define _USE_MATH_DEFINES
#include<math.h>
#include<stdio.h>
#include<string.h>

extern "C" {
#include <SDL2/SDL.h>
}

#define SCREEN_WIDTH	1344 //1344
#define SCREEN_HEIGHT	768 //768
#define BACKGROUND_HEIGHT  SCREEN_HEIGHT/4
#define UPEDGE 400
#define LEFTEDGE 0
#define RIGHTEDGE 2000
#define DOWNEDGE SCREEN_HEIGHT

#define TRUE 1
#define FALSE 0
#define UP 1
#define DOWN -1
#define LEFT -1
#define RIGHT 1
#define NO_ATTACK 0.0f

#define SCALE_SMALL 1.0f 
#define SCALE_BIG 2.0f

#define HIT_STREAK_TIMER 2.0
#define ATTACK_X 40
#define ATTACK_Y (ATTACK_X/2)
#define OPPONENT_W 90
#define OPPONENT_H 90 
#define SA_RANGE 10.0f
#define LA_RANGE 20.0f
#define PLAYER_HP 100.0f
#define PLAYER_SPEED 300

#define SHORT_A_TIMER 0.6f
#define LONG_A_TIMER 0.8f

#define MAX_OPPONENTS_TYPE1 3

#define ANIM_SPEED 0.10f
#define WALK_FRAMES 6

#define OPPONENT_SPEED 50.0f
#define OP_WAIT_TIME 10.0f
#define OP_CHARGE_DUR 2.0f
#define OP_CHARGE_SPEED 300.0f
#define OP_HIT_SPEED 3.0f
#define OP_CHARGE_Y_SPEED 20.0f
#define OP_DMG 10.0f
#define CHARGE_OPP 2
#define CHARGE_TIME 7.0f
#define ERROR_MAR_X 25.0f
#define ERROR_MAR_Y 5.0f
#define STUNE_AFTER_SHIT 2.0f
#define STUNE_AFTER_LHIT 3.0f
#define PLAYER_STUNE 0.2f
#define ACTUALL_HIT_FRAME 1.2f
#define MORE_HP_PER_LEVEL 20.0f
#define PLAYER_DAMAGE 10.0f
#define OP_AAT 2.5f


typedef struct Direction {
	int x;
	int y;
} Direction;

typedef struct Position {
	float x;
	float y;
} Position;

typedef struct Speed {
	double value;
} Speed;

typedef struct Attack {
	float short_time_s;
	float long_time_s;
} Attack;

typedef struct PlayerAnimation {
	SDL_Surface *south, *north, *east, *west;
	SDL_Surface *sa_south, *sa_north, *sa_east, *sa_west;
	SDL_Surface *la_south, *la_north, *la_east, *la_west, *tpp_west, *tpp_east;
	SDL_Surface *op_west, *tp_west, *p_west, *op_east, *tp_east, *p_east;
	SDL_Surface *background;
} PlayerAnimation;

typedef struct Player {
	Direction direction;
	Position position; 
	Speed speed;
	Attack attack;
	float scale;
	float time_to_end_attack_s;
	int long_attack;
	int short_attack;
	int lastDirX;
    int lastDirY;
	int targetHitted;
	int currentFrame;
	float animTimer;
	float hp;
	float hitTimer; //stune
} Player;

typedef struct Game {
	double camera_x;
	double stage_width;
	float percent;
	float range;
	int score;
	int hitStreak;
	float hitStreakTimer;
	int level;
} Game;

typedef struct Opponent {
	Position position;
	int alive;
	float scale;
	float hitTimer; //stune
	float speed;
	float attackTimer;
    float damage;
	int currentFrame;
    float animTimer;
    int isAttacking;
	int lastDirX;
	float chargeTimer;
	float hp;
} Opponent;

// draw a text txt on surface screen, starting from the point (x, y)
// charset is a 128x128 bitmap containing character images
void DrawString(SDL_Surface *screen, int x, int y, const char *text,
                SDL_Surface *charset) {
	int px, py, c;
	SDL_Rect s, d;
	s.w = 8;
	s.h = 8;
	d.w = 8;
	d.h = 8;
	while(*text) {
		c = *text & 255;
		px = (c % 16) * 8;
		py = (c / 16) * 8;
		s.x = px;
		s.y = py;
		d.x = x;
		d.y = y;
		SDL_BlitSurface(charset, &s, screen, &d);
		x += 8;
		text++;
		};
	};

// draw a surface sprite on a surface screen in point (x, y)
// (x, y) is the center of sprite on screen
void DrawSurface(SDL_Surface *screen, SDL_Surface *sprite, int x, int y, float scale) {
	SDL_Rect dest;
	int scaled_h = (int)(sprite->h*scale);
	int scaled_w = (int)(sprite->w*scale);

	dest.x = x - scaled_w / 2;
	dest.y = y - scaled_h / 2;
	dest.w =scaled_w;
	dest.h =scaled_h;
	SDL_BlitScaled(sprite, NULL, screen, &dest);
	};

// draw a single pixel
void DrawPixel(SDL_Surface *surface, int x, int y, Uint32 color) {
	if(x < 0 || x >= surface->w || y < 0 || y >= surface->h){
        return; 
    }
	int bpp = surface->format->BytesPerPixel;
	Uint8 *p = (Uint8 *)surface->pixels + y * surface->pitch + x * bpp;
	*(Uint32 *)p = color;
	};

// draw a vertical (when dx = 0, dy = 1) or horizontal (when dx = 1, dy = 0) line
void DrawLine(SDL_Surface *screen, int x, int y, int l, int dx, int dy, Uint32 color) {
	for(int i = 0; i < l; i++) {
		DrawPixel(screen, x, y, color);
		x += dx;
		y += dy;
		};
	};

// draw a rectangle of size l by k
void DrawRectangle(SDL_Surface *screen, int x, int y, int l, int k,
                   Uint32 outlineColor, Uint32 fillColor) {
	int i;
	DrawLine(screen, x, y, k, 0, 1, outlineColor);
	DrawLine(screen, x + l - 1, y, k, 0, 1, outlineColor);
	DrawLine(screen, x, y, l, 1, 0, outlineColor);
	DrawLine(screen, x, y + k - 1, l, 1, 0, outlineColor);
	for(i = y + 1; i < y + k - 1; i++)
		DrawLine(screen, x + 1, i, l - 2, 1, 0, fillColor);
	};

//drawing animated surface by cutting and takeing frames one by one 
void DrawAnimatedSurface(SDL_Surface *screen, SDL_Surface *sprite, int x, int y, float scale, int frame, int totalFrames){
    if(sprite == NULL) return;

	//calculate idth of sinle frame
    int frameW = sprite->w /totalFrames; 
    int frameH = sprite->h;

	//define source rectangle 9where to cut fromsprite sheet
    SDL_Rect src;
    src.x = frame * frameW;
    src.y = 0;
    src.w = frameW;
    src.h = frameH;

	//define destination rectangle where and how big to draw
    SDL_Rect dest;
    dest.w = (int)(frameW * scale);
    dest.h = (int)(frameH * scale);
	// coordinates are centre of 
    dest.x = x - dest.w / 2;
    dest.y = y - dest.h / 2;

    SDL_BlitScaled(sprite, &src, screen, &dest);
}
SDL_Surface* LoadTransparentBMP(const char* path, SDL_PixelFormat* format){
    SDL_Surface* surface = SDL_LoadBMP(path);
    if(surface == NULL){
        printf("SDL_LoadBMP(bmp) error: %s\n", SDL_GetError());
		return NULL;
    }
    // set white color as transparent
    SDL_SetColorKey(surface, SDL_TRUE, SDL_MapRGB(surface->format, 255, 255, 255));
    return surface;
}
//set values
void SetPlayerValues(Player *player){
	player->position.x = 100.0f;
	player->position.y = 300.0f;
	player->direction.x =0;
	player->direction.y =0;
	player->speed.value = PLAYER_SPEED;
	player->scale = 1.0f;
	player->attack.short_time_s =SHORT_A_TIMER;
	player->attack.long_time_s =LONG_A_TIMER;
	player->time_to_end_attack_s=0.0f;
	player->long_attack =FALSE;
	player->short_attack =FALSE;
	player->lastDirX =0;
	player->lastDirY =DOWN;
	player->hp=PLAYER_HP;
} 

void SetValuesIfNoAction(Player *player, Game *game){
	if(game->hitStreakTimer <=0){
		game->hitStreakTimer=0;
		game->hitStreak=0;
	}
	if(player->time_to_end_attack_s <0){
		player->targetHitted = FALSE;
   		player->short_attack = FALSE;
   		player->long_attack = FALSE;
	}
}

void SetGameValues(Game *game){
	game->camera_x = 0.0;
	game->stage_width = RIGHTEDGE;
	game->hitStreak =0;
	game->score =0;
	game->level=1;
}

void SetOpponentValues(Opponent *opponent, int level){
	//y value should be between UPEDGE and DOWNEDGE - (OPPONENT_H * scale) 
	// x value between LEFT EDGE and RIGHT EDGE 
	float base_hp = 50.0f;
	for(int i =0; i <MAX_OPPONENTS_TYPE1;i++){
        opponent[i].alive = 1;
        opponent[i].hitTimer = 0.0f;
		opponent[i].speed = OPPONENT_SPEED;
		opponent[i].attackTimer = 0.0f;
        opponent[i].damage = OP_DMG;
		opponent[i].chargeTimer = CHARGE_TIME;
		opponent[i].hp = base_hp + (level*MORE_HP_PER_LEVEL);
    }

	opponent[0].position.x = 600.0f;
	opponent[0].position.y = 500.0f;

	opponent[1].position.x = 1200.0f;
	opponent[1].position.y = 650.0f;

	opponent[2].position.x = 1800.0f;
	opponent[2].position.y = 680.0f;
}

void InicializeGameModels(PlayerAnimation *animation, SDL_PixelFormat* format){
	animation->south = LoadTransparentBMP("./south.bmp", format);
	animation->north = LoadTransparentBMP("./north.bmp", format);
	animation->east = LoadTransparentBMP("./east.bmp",format);
	animation->west = LoadTransparentBMP("./west.bmp",format);
	animation->sa_east = LoadTransparentBMP("./sa_east.bmp",format);
	animation->sa_south = LoadTransparentBMP("./sa_south.bmp", format);
	animation->sa_north = LoadTransparentBMP("./sa_north.bmp", format);
	animation->sa_west = LoadTransparentBMP("./sa_west.bmp",format);
	animation->la_east = LoadTransparentBMP("./la_east.bmp",format);
	animation->la_south = LoadTransparentBMP("./la_south.bmp",format);
	animation->la_north = LoadTransparentBMP("./la_north.bmp", format);
	animation->la_west = LoadTransparentBMP("./la_west.bmp",format);
	animation->op_west = LoadTransparentBMP("./op_west.bmp", format);
	animation->tp_west = LoadTransparentBMP("./tp_west.bmp", format);
	animation->p_west = LoadTransparentBMP("./p_west.bmp", format);
	animation->op_east = LoadTransparentBMP("./op_east.bmp", format);
	animation->tp_east = LoadTransparentBMP("./tp_east.bmp", format);
	animation->p_east = LoadTransparentBMP("./p_east.bmp", format);
	animation->tpp_east = LoadTransparentBMP("./tpp_east.bmp", format);
	animation->tpp_west = LoadTransparentBMP("./tpp_west.bmp", format);
	animation->background = SDL_LoadBMP("./background.bmp");
}

//camera handling 
void HandleCamera(Game *game, Player *player){
	//centre the camera on player
	game->camera_x = player->position.x - SCREEN_WIDTH/2;
	if(game->camera_x <0){
		game->camera_x =0;
	}
	if(game->camera_x >game->stage_width - SCREEN_WIDTH){
		game->camera_x = game->stage_width - SCREEN_WIDTH;
	}
	if(game->stage_width < SCREEN_WIDTH){
		game->camera_x = 0;
	}
}

//player functions
SDL_Surface* CheckCurrentAnimation(PlayerAnimation *animation, Player* player, int lastDirX , int lastDirY){
	if(player->hitTimer >0){
		if(lastDirX == RIGHT){
			return animation->tpp_east;
		}else if(lastDirX == LEFT){
			return animation->tpp_west;
		}
		return animation->tpp_east;
	}
	if(player->time_to_end_attack_s >0.0f && player->short_attack ==1){
        if(lastDirY == UP){
			return animation->sa_north;
		}
        if(lastDirY == DOWN){
			return animation->sa_south;
		}
        if(lastDirX == LEFT){
			return animation->sa_west;
		}
        if(lastDirX == RIGHT){
			return animation->sa_east;
		}
		return animation->sa_east;
	// player long attack
    }if(player->time_to_end_attack_s >0.0f && player->long_attack ==1){
        if(lastDirY == UP){
			return animation->la_north;
		}
        if(lastDirY == DOWN){
			return animation->la_south;
		}
        if(lastDirX == LEFT){
			return animation->la_west;
		}
        if(lastDirX == RIGHT){
			return animation->la_east;
		}
		return animation->la_east;
	//player moving, not attacking
	}else if(player->direction.x !=0 || player->direction.y !=0){
        if(player->direction.y == UP){
			return animation->north;
		}
        if(player->direction.y == DOWN){
			return animation->south;
		}
        if(player->direction.x == LEFT){
			return animation->west;
		}
        if(player->direction.x == RIGHT){
			return animation->east;
		}
		return animation->south;
    }else{
		if(lastDirY == UP){
			return animation->north;
		}
        if(lastDirY == DOWN){
			return animation->south;
		}
        if(lastDirX == LEFT){
			return animation->west;
		}
        if(lastDirX == RIGHT){
			return animation->east;
		}
		return animation->south;
	}
}

void HandlePlayerMovement(Player *player, double delta){
	if(player->hitTimer >0){
		return;
	}
	if(player->direction.y == UP){
		player->position.y -= player->speed.value * delta;
	}
	if(player->direction.y == DOWN){
		player->position.y += player->speed.value * delta;
	}
	if(player->direction.x == RIGHT){
		player->position.x += player->speed.value * delta;
	}
	if(player->direction.x == LEFT){
		player->position.x -= player->speed.value * delta;
	}
	if(player->direction.x !=0){
		player->lastDirX = player->direction.x;
		player->lastDirY =0;
	}
	if(player->direction.y !=0){
		player->lastDirY = player->direction.y;
		player->lastDirX =0;
	}
}

float HandleScale(Game* game, float y){
	// count playable range
	game->range = DOWNEDGE - UPEDGE;
	// from 0.0 to 1.00 how far the entity is
	game->percent = (y-UPEDGE) / game->range;
	if(game->percent < 0.0f){
		game->percent = 0.0f;
	}
    if(game->percent > 1.0f){
		game->percent = 1.0f;
	}
	// return scale between small and big depends on position 
	return SCALE_SMALL + (game->percent * SCALE_BIG);
}

void CheckIfPlayerInBorder(Player *player, Game *game, SDL_Surface *AnimationToDraw){
		int singleFrameW = AnimationToDraw->w /WALK_FRAMES;
		int current_playerW = (int)(singleFrameW * player->scale) /2;
		int current_playerH = (int)(AnimationToDraw->h * player->scale) /2;

		if(player->position.x < 0 + current_playerW){
			player->position.x =0 + current_playerW;
		}
		if(player->position.x > game->stage_width - current_playerW){
			player->position.x = game->stage_width - current_playerW;
		}
		if(player->position.y < UPEDGE){
			player->position.y =UPEDGE;
		}
		if(player->position.y > SCREEN_HEIGHT - current_playerH){
			player->position.y = SCREEN_HEIGHT - current_playerH;
		}
}
//ow means opponent width and etc , same as with hitboxes
int CheckIfOpponentHitted(float hx, float hy, float hw, float hh, float ox, float oy, float  ow, float oh){
	return(hx < ox + ow && hx +hw >ox && hy< oy+oh && hy+hh >oy);
}

void HandleAttacks(Player *player, Game *game, Opponent *opponent){
	if(player->time_to_end_attack_s >0  && player->targetHitted ==FALSE){
		float range =0.0f;
		//hitbox width and etc.
		float hx =0.0f;
		float hy =0.0f;
		float hw =0.0f;
		float hh =0.0f;
		if(player->short_attack ==1){
			range = SA_RANGE;
		}else if(player->long_attack ==1){
			range = LA_RANGE;
		}
		//attack range is scaled
		range *= player->scale;

		if(player->lastDirX == RIGHT){
			hx = player->position.x; //start hitbox at player position
			hy = player->position.y -(ATTACK_Y*player->scale); // vertically center the box 
			hw = range; // the box width, so extending foward is range of attack
			hh = ATTACK_X*player->scale; // height of hitobx defined times scale
		}else if(player->lastDirX == LEFT){
			hx = player->position.x - range;
			hy = player->position.y -(ATTACK_Y*player->scale);
			hw = range;
			hh = ATTACK_X*player->scale;
		}else if(player->lastDirY == UP){
			hx = player->position.x - (ATTACK_Y*player->scale);
			hy = player->position.y -range;
			hh = range;
			hw = ATTACK_X*player->scale;
		}else if(player->lastDirY == DOWN){
			hx =player->position.x - (ATTACK_Y*player->scale);
			hy = player->position.y;
			hh = range;
			hw = ATTACK_X*player->scale;
		}
		int hitAny = FALSE;

		for(int i=0;i<MAX_OPPONENTS_TYPE1;i++){
			if(opponent[i].alive){
				// pos.x - opp_w/2 -> top left X and same for Y, becasue function which check hitnboxes needed top left corner
				if(CheckIfOpponentHitted(hx,hy,hw,hh,opponent[i].position.x - OPPONENT_W/2,
					opponent[i].position.y -OPPONENT_H/2, OPPONENT_W *opponent[i].scale, OPPONENT_H* opponent[i].scale)){
					game->hitStreakTimer = HIT_STREAK_TIMER;
					game->hitStreak++;
					game->score += 100*(game->hitStreak);
					player->targetHitted =TRUE;
					if(player->short_attack ==TRUE){
						opponent[i].hitTimer =STUNE_AFTER_SHIT;
					}else if(player->long_attack ==TRUE){
						opponent[i].hitTimer =STUNE_AFTER_LHIT;
					}
					float damage = PLAYER_DAMAGE;
					opponent[i].hp -= damage;
					hitAny = TRUE;
    
    				if(opponent[i].hp <= 0){
     	   				opponent[i].alive = 0;
        				game->score += 500; // Bonus for killing
    				}
				}	
			}
		}
		if(hitAny){
            player->targetHitted = TRUE;
        }
	}
}

void AnimatedMovement(Player *player, double delta){
	if(player->direction.x !=0 || player->direction.y !=0 ||player->time_to_end_attack_s > 0){
		player->animTimer += (float)delta;
		if(player->animTimer >=ANIM_SPEED){
			player->animTimer =0;
			player->currentFrame =(player->currentFrame+1)%WALK_FRAMES;
		}
	}else{
		// 0 frame is where player is staying 
		player->currentFrame=0;
		player->animTimer =0;
	}
}

// opponents functions
void HandleOpponentsMovement(Opponent *opponent, Player *player, double delta){
    for(int i = 0; i < MAX_OPPONENTS_TYPE1; i++){
        if(opponent[i].alive && opponent[i].hitTimer <= 0){
            float v_speed =opponent[i].speed;
			float current_opp_h = OPPONENT_H * opponent[i].scale;
			//charging opponent
            if(i ==CHARGE_OPP){
                opponent[i].chargeTimer -=(float)delta;
                if(opponent[i].chargeTimer <= 0 && opponent[i].chargeTimer > -OP_CHARGE_DUR){
                    v_speed = OP_CHARGE_SPEED;
                } 
                else if(opponent[i].chargeTimer <= -OP_CHARGE_DUR){
                    opponent[i].chargeTimer =OP_WAIT_TIME;
                }
                else{
                    v_speed = OPPONENT_SPEED*0.5f;
                }
            }

            if(player->position.x > opponent[i].position.x + ERROR_MAR_X){
                opponent[i].position.x += v_speed * delta;
                opponent[i].lastDirX = RIGHT;
            }else if(player->position.x < opponent[i].position.x - ERROR_MAR_X){
                opponent[i].position.x -= v_speed * delta;
                opponent[i].lastDirX=LEFT;
            }

			// if opponent charging, harder for him to go up or down
            float y_speed = (i == CHARGE_OPP && opponent[i].chargeTimer <= 0) ? OP_CHARGE_Y_SPEED : opponent[i].speed;
            if(player->position.y > opponent[i].position.y + ERROR_MAR_Y){
                opponent[i].position.y += y_speed * delta;
            }else if(player->position.y < opponent[i].position.y - ERROR_MAR_Y){
                opponent[i].position.y -=y_speed*delta;
            }
            
			if(opponent[i].position.y <UPEDGE){
                opponent[i].position.y =UPEDGE;
            }
            if(opponent[i].position.y >DOWNEDGE - (current_opp_h / 2)){
                opponent[i].position.y=DOWNEDGE - (current_opp_h / 2);
        	}
        }
    }
}

void HandleOpponentAttack(Opponent *opponent, Player *player, double delta){
    for(int i=0; i<MAX_OPPONENTS_TYPE1; i++){
        if(!opponent[i].alive){
			continue;
		}
		if(opponent[i].attackTimer > 0){
            opponent[i].attackTimer -= (float)delta;
        }
        float dist_x = fabs(player->position.x - opponent[i].position.x);
        float dist_y = fabs(player->position.y - opponent[i].position.y);
		//im using distance to player instead of direction because my player can be on top of player and could be invincible 
        if(dist_x < 40.0f && dist_y<20.0f && opponent[i].hitTimer <= 0 && opponent[i].attackTimer <= 0){
            player->hp -= opponent[i].damage;
			player->hitTimer = PLAYER_STUNE;
			opponent[i].attackTimer = OP_HIT_SPEED;
			if(player->hp <0){
				player->hp =0;
			}
    	}
	}
}

void AnimatedOpponentMovement(Opponent *opponent, double delta){
    for(int i = 0; i < MAX_OPPONENTS_TYPE1; i++){
        if(opponent[i].alive){
            // if hitted
            if(opponent[i].hitTimer > 0){
                opponent[i].animTimer = 0;
				if(opponent[i].hitTimer >STUNE_AFTER_SHIT - ACTUALL_HIT_FRAME){
					opponent[i].currentFrame = 3; // in 3rd frame look like taking the puch actually
				}else{
					opponent[i].currentFrame =0; //wait for stune end in 0 frame
				}
			//charge
            }else if(i==CHARGE_OPP && opponent[i].chargeTimer <= 0 && opponent[i].chargeTimer > -OP_CHARGE_DUR){
                opponent[i].currentFrame = 4;
                opponent[i].animTimer = 0;
            }else{
                opponent[i].animTimer += (float)delta;
				//when grater than anim_speed i move to another frame 
                if(opponent[i].animTimer >= ANIM_SPEED){
                    opponent[i].animTimer = 0;
					//modulo loops the frame, all drawn, go to first one
                    opponent[i].currentFrame = (opponent[i].currentFrame + 1) % WALK_FRAMES;
                }
            }
        }else{
            opponent[i].currentFrame = 0;
            opponent[i].animTimer = 0;
        }
    }
}

SDL_Surface* CheckOpponentAnimation(Opponent *opponent, PlayerAnimation *animation){
    if(opponent->lastDirX == RIGHT) {
        if(opponent->hitTimer > 0){
			return animation->tp_east;
		}
		// attacktimer is setted for 3.0s so 0.5s is animation , opponent attack animation timer
        if(opponent->attackTimer > OP_AAT){
			return animation->p_east;
		}
        return animation->op_east;
    }else{
        if(opponent->hitTimer > 0){
			return animation->tp_west;
		}
        if(opponent->attackTimer > OP_AAT){
			return animation->p_west;
		}
        return animation->op_west;
    }
}

int AreAllOpponentsDead(Opponent *opponent){
    for(int i=0; i <MAX_OPPONENTS_TYPE1;i++){
        if(opponent[i].alive){
			return FALSE;
		}
    }
    return TRUE;
}

// game functions
void FreeModelsMemory(PlayerAnimation *animation){
	SDL_FreeSurface(animation->south);
	SDL_FreeSurface(animation->sa_south);
	SDL_FreeSurface(animation->la_south);
	SDL_FreeSurface(animation->north);
	SDL_FreeSurface(animation->sa_north);
	SDL_FreeSurface(animation->la_north);
	SDL_FreeSurface(animation->east);
	SDL_FreeSurface(animation->sa_east);
	SDL_FreeSurface(animation->la_east);
	SDL_FreeSurface(animation->west);
	SDL_FreeSurface(animation->sa_west);
	SDL_FreeSurface(animation->la_west);
	SDL_FreeSurface(animation->op_west);
	SDL_FreeSurface(animation->tp_west);
	SDL_FreeSurface(animation->p_west);
	SDL_FreeSurface(animation->p_east);
	SDL_FreeSurface(animation->op_east);
	SDL_FreeSurface(animation->tp_east);
	SDL_FreeSurface(animation->tpp_east);
	SDL_FreeSurface(animation->tpp_west);
	SDL_FreeSurface(animation->background);
}

void DrawCombo(SDL_Surface *screen, SDL_Surface *charset, Player *player, Game *game, double worldTime){
	if(game->hitStreak > 1){
    	char comboText[64];
    	sprintf(comboText, "COMBO X%d", game->hitStreak);
		// converted world to screen using camera
		int red = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
		// strlen * 8 is the total width of the text in pixels
        // dividing by 2 centers the text to the players x
		int comboX = (int)(player->position.x - game->camera_x - (strlen(comboText) * 8 / 2));
		//placing text above players head
    	int comboY = (int)(player->position.y - OPPONENT_H - 60);
		//bouncing effect using sin 
		//15 is speed , 10 is height of bounce 
		int bounce = (int)(sin(worldTime * 15.0f) * 10.0f);
    	DrawRectangle(screen, comboX - 2, comboY + bounce - 2, strlen(comboText) * 8 + 4, 12, red, red);
    	DrawString(screen, comboX, comboY + bounce, comboText, charset);
	}
}

void DrawGameOver(SDL_Surface *screen, SDL_Surface *charset, float hp) {
    if(hp<=0){
        const char* text1 = "GAME OVER";
        const char* text2 = "PRESS N FOR NEW GAME";
		// positions to draw 
        int x1 = SCREEN_WIDTH / 2 - (strlen(text1) * 8) / 2;
        int y1 = SCREEN_HEIGHT / 2 - 20;
        int x2 = SCREEN_WIDTH / 2 - (strlen(text2) * 8) / 2;
        int y2 = SCREEN_HEIGHT / 2 + 10;
        DrawString(screen, x1, y1, text1, charset);
        DrawString(screen, x2, y2, text2, charset);
    }
}

void DrawBackground(PlayerAnimation *animation, Game *game, SDL_Surface *screen){
	if(animation->background != NULL){
    	//screen width after scale
    	float bgScale = (float)SCREEN_HEIGHT / animation->background->h;
    	int scaledBgW = (int)(animation->background->w * bgScale);
		int firstBgToDraw = (int)(game->camera_x / scaledBgW);
    
		// drawing as much as needed to cover entire screenwidth
    	for(int i = firstBgToDraw; i <= firstBgToDraw + 2; i++){
        	SDL_Rect bgDest;
        	bgDest.x = (int)(i * scaledBgW - game->camera_x); //i-th position depend on camera
        	bgDest.y = 0;
        	bgDest.w = scaledBgW;
        	bgDest.h = SCREEN_HEIGHT;
        
			SDL_BlitScaled(animation->background, NULL, screen, &bgDest);
   		}
	}
}

void PlayerShortAttackValues(Player *player){
	if(player->time_to_end_attack_s <= 0.0f && player->hp>0){
		player->time_to_end_attack_s = player->attack.short_time_s;
		player->direction.x =0;
		player->direction.y =0;
		player->short_attack =TRUE;
		player->long_attack=FALSE;
		player->targetHitted=FALSE;
	}
}

void PlayerLongAttackValues(Player *player){
	if(player->time_to_end_attack_s <= 0.0f && player->hp>0){
		player->time_to_end_attack_s = player->attack.long_time_s;
		player->direction.x =0;
		player->direction.y =0;
		player->long_attack =TRUE;
		player->short_attack=FALSE;
		player->targetHitted = FALSE;
	}
}

void ValuesMinusDelta(Player *player, Game *game, Opponent *opponent, double delta){
	player->time_to_end_attack_s -=delta;
	game->hitStreakTimer -=delta;
	if(player->hitTimer>0){
		player->hitTimer -=delta;
	}
	for(int i=0;i<MAX_OPPONENTS_TYPE1; i++){
    	if(opponent[i].hitTimer >0){
    		opponent[i].hitTimer -= delta;
    	}
	}
}

void HandleEvents(Player *player, Game *game, Opponent *opponent, int *quit, SDL_Event *event){
	while(SDL_PollEvent(event)){
		switch(event->type) {
			case SDL_KEYDOWN:
				switch(event->key.keysym.sym){
					case SDLK_ESCAPE:
					case SDLK_q:{
						*quit =1;
						break;
					}
					case SDLK_n:{
						SetPlayerValues(player);
						SetGameValues(game);
						SetOpponentValues(opponent, game->level);
						break;
					}
					case SDLK_UP:
					case SDLK_w:{
						if(player->time_to_end_attack_s <=NO_ATTACK && player->hp>0){
							player->direction.y = UP;
						}
						break;
					}
					case SDLK_DOWN:
					case SDLK_s:{
						if(player->time_to_end_attack_s <=NO_ATTACK && player->hp>0){
							player->direction.y = DOWN;
						}
						break;
					}
					case SDLK_LEFT:
					case SDLK_a:{
						if(player->time_to_end_attack_s <=NO_ATTACK && player->hp>0){
							player->direction.x = LEFT;
						}
						break;
					}
					case SDLK_RIGHT:
					case SDLK_d:{
						if(player->time_to_end_attack_s <=NO_ATTACK && player->hp>0){
							player->direction.x = RIGHT;
						}
						break;
					}
					case SDLK_e:{
						PlayerShortAttackValues(player);
						break;
					}
					case SDLK_r:{
						PlayerLongAttackValues(player);
						break;
					}
				}
				break;
			case SDL_KEYUP:
				switch(event->key.keysym.sym){
					case SDLK_UP:
					case SDLK_w:{
						player->direction.y = 0;
						break;
					}
					case SDLK_DOWN:
					case SDLK_s:{
						player->direction.y = 0;
						break;
					}
					case SDLK_LEFT:
					case SDLK_a:{
						player->direction.x = 0;
						break;
					}
					case SDLK_RIGHT:
					case SDLK_d:{
						player->direction.x = 0;
						break;
					}	
				}
				break;
			case SDL_QUIT:
				*quit = 1;
				break;
			};
		};
}
// main
#ifdef __cplusplus
extern "C"
#endif
int main(int argc, char **argv) {
	int t1, t2, quit, frames, rc;
	double delta, worldTime, fpsTimer, fps, distance, southSpeed;
	SDL_Event event;
	SDL_Surface *screen, *charset;
	SDL_Texture *scrtex;
	SDL_Window *window;
	SDL_Renderer *renderer;

	// console window is not visible, to see the printf output
	// the option:
	// project -> szablon2 properties -> Linker -> System -> Subsystem
	// must be changed to "Console"
	printf("wyjscie printfa trafia do tego okienka\n");
	printf("printf output goes here\n");

	if(SDL_Init(SDL_INIT_EVERYTHING) != 0) {
		printf("SDL_Init error: %s\n", SDL_GetError());
		return 1;
		}
//	rc = SDL_CreateWindowAndRenderer(0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP,
//	                                 &window, &renderer);
	//rc = SDL_CreateWindowAndRenderer(SCREEN_WIDTH, SCREEN_HEIGHT, 0, &window, &renderer);
	rc = SDL_CreateWindowAndRenderer(0, 0, SDL_WINDOW_FULLSCREEN_DESKTOP, &window, &renderer);
	if(rc != 0) {
		SDL_Quit();
		printf("SDL_CreateWindowAndRenderer error: %s\n", SDL_GetError());
		return 1;
		};
	
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	SDL_RenderSetLogicalSize(renderer, SCREEN_WIDTH, SCREEN_HEIGHT);
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

	SDL_SetWindowTitle(window, "GAME");


	screen = SDL_CreateRGBSurface(0, SCREEN_WIDTH, SCREEN_HEIGHT, 32,
	                              0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);

	scrtex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
	                           SDL_TEXTUREACCESS_STREAMING,
	                           SCREEN_WIDTH, SCREEN_HEIGHT);
	// disabled cursor seeing
	SDL_ShowCursor(SDL_DISABLE);

	// load cs8x8 bmp
	charset = SDL_LoadBMP("./cs8x8.bmp");
	if(charset == NULL) {
		printf("SDL_LoadBMP(cs8x8.bmp) error: %s\n", SDL_GetError());
		SDL_FreeSurface(screen);
		SDL_DestroyTexture(scrtex);
		SDL_DestroyWindow(window);
		SDL_DestroyRenderer(renderer);
		SDL_Quit();
		return 1;
		};
	SDL_SetColorKey(charset, true, 0x000000);

	PlayerAnimation animation;
	InicializeGameModels(&animation, screen->format);

	if(animation.south == NULL || animation.east == NULL || animation.west == NULL || animation.north == NULL){
    	printf("SDL_LoadBMP(bmp) error: %s\n", SDL_GetError());
    	SDL_FreeSurface(charset);
    	SDL_FreeSurface(screen);
    	SDL_DestroyTexture(scrtex);
    	SDL_DestroyWindow(window);
    	SDL_DestroyRenderer(renderer);
    	SDL_Quit();
    	return 1; // end of proram with error
	}

	char text[128];
	int black = SDL_MapRGB(screen->format, 0x00, 0x00, 0x00);
	int green = SDL_MapRGB(screen->format, 0x00, 0xFF, 0x00);
	int red = SDL_MapRGB(screen->format, 0xFF, 0x00, 0x00);
	int blue = SDL_MapRGB(screen->format, 0x11, 0x11, 0xCC);
	int sky = SDL_MapRGB(screen->format, 109, 158, 237);

	Player player;
	SetPlayerValues(&player);
	Game game;
	SetGameValues(&game);
	Opponent opponent[MAX_OPPONENTS_TYPE1];
	SetOpponentValues(opponent, game.level);
	//set spawn direction
	SDL_Surface *AnimationToDraw = animation.south;
	SDL_Surface *OpponentToDraw = animation.op_west;

	t1 = SDL_GetTicks();

	frames = 0;
	fpsTimer = 0;
	fps = 0;
	quit = 0;
	worldTime = 0;

	while(!quit){
		t2 = SDL_GetTicks();
		// here t2-t1 is the time in milliseconds since
		// the last screen was drawn
		// delta is the same time in seconds
		delta = (t2 - t1) * 0.001;
		t1 = t2;
		worldTime += delta;
		ValuesMinusDelta(&player, &game, opponent, delta);
		
		SetValuesIfNoAction(&player, &game);
		AnimatedMovement(&player, delta);
		AnimatedOpponentMovement(opponent, delta);

		player.scale =HandleScale(&game, player.position.y);
		HandlePlayerMovement(&player, delta);
		HandleOpponentsMovement(opponent, &player, delta);
		HandleOpponentAttack(opponent, &player, delta);

		AnimationToDraw = CheckCurrentAnimation(&animation, &player, player.lastDirX, player.lastDirY);
		
		HandleAttacks(&player, &game, opponent);
		CheckIfPlayerInBorder(&player, &game, AnimationToDraw);
		HandleCamera(&game, &player);

		SDL_FillRect(screen, NULL, sky);
		DrawBackground(&animation, &game, screen);

		//drawing opponents
		for(int i=0;i<MAX_OPPONENTS_TYPE1;i++){
			if(opponent[i].alive){
				OpponentToDraw = CheckOpponentAnimation(&opponent[i], &animation);
				opponent[i].scale = HandleScale(&game, opponent[i].position.y);
				//subtract camera_x from the players world position
				//player is at 1500 and camera is at 1000, the player is drawn on 500
				DrawAnimatedSurface(screen, OpponentToDraw, (int)(opponent[i].position.x - game.camera_x), 
        		(int)(opponent[i].position.y), opponent[i].scale, opponent[i].currentFrame, WALK_FRAMES);
			}
		}
		// using camera same as commentde higher
		DrawAnimatedSurface(screen, AnimationToDraw, (int)(player.position.x - game.camera_x), (int)(player.position.y), 
        player.scale, player.currentFrame,WALK_FRAMES);
	
		fpsTimer += delta;
		if(fpsTimer > 0.5){
			fps = frames * 2;
			frames = 0;
			fpsTimer -= 0.5;
			};

		DrawRectangle(screen, 20, 20, 204, 24, red, black); 

		if(player.hp > 0){
		    DrawRectangle(screen, 22, 22, (int)(player.hp * 2), 20, green, green);
		}

		sprintf(text, "HEALTH: %.0f%%", player.hp);
		DrawString(screen, 25, 28, text, charset);

		sprintf(text, "TIME: %.1lf s", worldTime);
		DrawString(screen, SCREEN_WIDTH - 150, 20, text, charset);

		sprintf(text, "SCORE: %06d", game.score);
		DrawString(screen, SCREEN_WIDTH - 150, 35, text, charset);

		DrawCombo(screen, charset , &player, &game, worldTime);
		DrawGameOver(screen, charset, player.hp);
		SDL_UpdateTexture(scrtex, NULL, screen->pixels, screen->pitch);
//		SDL_RenderClear(renderer);
		SDL_RenderCopy(renderer, scrtex, NULL, NULL);
		SDL_RenderPresent(renderer);

		HandleEvents(&player, &game, opponent, &quit, &event);
		if(AreAllOpponentsDead(opponent)){
    		game.level++;
    		SetOpponentValues(opponent, game.level);
			SetPlayerValues(&player);
		}
		frames++;
		};

	// zwolnienie powierzchni / freeing all surfaces
	FreeModelsMemory(&animation);
	SDL_FreeSurface(charset);
	SDL_FreeSurface(screen);
	SDL_DestroyTexture(scrtex);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);

	SDL_Quit();
	return 0;
	};
