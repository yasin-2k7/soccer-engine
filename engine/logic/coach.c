#include "coach.h"
#include "core/constants.h"
#include "entities/ball.h"
#include "entities/team.h"
#include "game/scene.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <stdbool.h>
#include <time.h>
#include "game/possession.h"

static Vec2 team1_centroid_current = {CENTER_X, CENTER_Y};
static Vec2 team2_centroid_current = {CENTER_X, CENTER_Y};

static Vec2 team1_centroid_target = {CENTER_X - 200, CENTER_Y};
static Vec2 team2_centroid_target = {CENTER_X + 200, CENTER_Y};

static int freeze_time_1[PLAYER_COUNT] = {0};
static int freeze_time_2[PLAYER_COUNT] = {0};

float x_to_kick;
float y_to_kick;

int kick_off_flag = 0;
int goal_kick_flag = 0;
int throw_in_flag = 0;

// Set to false to let the other team use their own logic (if you implement it)
// Set to true to test your logic on both teams
bool coach_both_teams = false;

/* -------------------------------------------------------------------------
 * Logic Functions
 *  TODO 1: You must implement the following functions in Phase 2.
 *        Each player in each team has its own functions.
 *        You can add new functions, but are NOT ALLOWED to remove
 *        the existing functions or change their structure.
 * ------------------------------------------------------------------------- 
 * ⚠️ STUDENT RULES FOR PHASE 2:
 * You are restricted to modifying ONLY specific variables in each function:
 *
 * 1. MOVEMENT FUNCTIONS (movement_logic_X_Y):
 * Allowed: player->velocity
 * Goal:    Determine the direction and speed of movement.
 *
 * 2. SHOOTING FUNCTIONS (shooting_logic_X_Y):
 * Allowed: ball->velocity
 * Goal:    Determine the direction and power of the kick/pass.
 *
 * 3. CHANGE STATE FUNCTIONS (change_state_logic_X_Y):
 * Allowed: player->state
 * Goal:    Switch between IDLE, MOVING, SHOOTING, or INTERCEPTING.
 *
 * NOTE: Directly modifying any other attributes will be flagged as a violation.
 * Thank you for your attention to this matter!
 * ------------------------------------------------------------------------- */

float LengthVec2(struct Vec2 a,struct Vec2 b) { return sqrt((a.x-b.x) * (a.x-b.x) + (a.y-b.y) * (a.y-b.y)); }

void check_pass(struct Player *self, const struct Scene *scene){
    if (self->team == 1){
        int i = rand() % 6;
            struct Player* teammate = scene->first_team->players[i];
            if (teammate != self){
                bool forward = (teammate->position.x > self->position.x);
                bool backward_ok = (self->position.x - teammate->position.x < 100);
                bool close_enough = (LengthVec2(teammate->position, self->position) < 350.0);

                if ((forward || backward_ok) && close_enough) {
                    int flag = 0;
                    float dx = teammate->position.x - self->position.x;
                    float dy = teammate->position.y - self->position.y;
                    if (fabs(dx) < 10) dx = dx < 0 ? -10.0f : 10.0f; 
                    float m = dy / dx;
                    float b = self->position.y - m * self->position.x;
                    float w = 20.0f;
                    for (int j = 0; j < PLAYER_COUNT; j++)
                    {
                        struct Player* opp = scene->second_team->players[j];
                        if ((opp->position.y < m*opp->position.x + b + w*sqrt(1+m*m)) && (opp->position.y > m*opp->position.x + b - w*sqrt(1+m*m)) && ((opp->position.x - self->position.x)*(opp->position.x - teammate->position.x) <= 0) && ((opp->position.y - self->position.y)*(opp->position.y - teammate->position.y) <= 0))
                            flag = 1;
                    }
                    if (flag == 0) {
                        x_to_kick = teammate->position.x;
                        y_to_kick = teammate->position.y;
                        int j = 0;
                        if (i == 3)
                            j = 15;
                        int base = forward ? 1 : 2;  
                        if (rand() % (base + j) == 0)
                            self->state = SHOOTING;
                    }
                }
            }
        
    }
    else{
        int i = rand() % 6;
            struct Player* teammate = scene->second_team->players[i];
            if (teammate != self){
                bool forward = (teammate->position.x < self->position.x);
                bool backward_ok = (teammate->position.x - self->position.x < 100);
                bool close_enough = (LengthVec2(teammate->position, self->position) < 350.0);

                if ((forward || backward_ok) && close_enough) {
                    int flag = 0;
                    float dx = teammate->position.x - self->position.x;
                    float dy = teammate->position.y - self->position.y;
                    if (fabs(dx) < 10) dx = dx < 0 ? -10.0f : 10.0f; 
                    float m = dy / dx;
                    float b = self->position.y - m * self->position.x;
                    float w = 20.0f;
                    for (int j = 0; j < PLAYER_COUNT; j++)
                    {
                        struct Player* opp = scene->first_team->players[j];
                        if ((opp->position.y < m*opp->position.x + b + w*sqrt(1+m*m)) && (opp->position.y > m*opp->position.x + b - w*sqrt(1+m*m)) && ((opp->position.x - self->position.x)*(opp->position.x - teammate->position.x) <= 0) && ((opp->position.y - self->position.y)*(opp->position.y - teammate->position.y) <= 0))
                            flag = 1;
                    }
                    if (flag == 0) {
                        int j = 0;
                        if (i == 3)
                            j = 15;
                        x_to_kick = teammate->position.x;
                        y_to_kick = teammate->position.y;
                        int base = forward ? 1 : 2;  
                        if (rand() % (base + j) == 0)
                            self->state = SHOOTING;
                    }
                }
            }
        
    }
}

void set_ball_velocity(struct Player *self, const struct Scene *scene){
    float max_ball_speed = 3.0f * MAX_BALL_VELOCITY / 4.0f + ((MAX_BALL_VELOCITY / (11.0f - (float)(self->talents.shooting))) / 4.0f);
    float speed_rate = (float)(rand() % 2 + 9) / 10.0f;
    Vec2 direction;
    direction.x = x_to_kick - self->position.x;
    direction.y = y_to_kick - self->position.y;
    float size = sqrt(direction.x * direction.x + direction.y * direction.y);
    direction.x = direction.x / size;
    direction.y = direction.y / size;
    scene->ball->velocity.x = speed_rate * max_ball_speed * direction.x;
    scene->ball->velocity.y = speed_rate * max_ball_speed * direction.y;
}

void set_dir_gk(struct Player *self, const struct Scene *scene, Vec2 * direction){
    if (self->team == 1){
        Vec2 goal_center;
        goal_center.x = PITCH_X - 20;
        goal_center.y = CENTER_Y;
        float target_x = (scene->ball->position.x - 40) / (CENTER_X - 40) * 80 + 40;
        float slope = (scene->ball->position.y - goal_center.y) / (scene->ball->position.x - goal_center.x);
        float target_y = goal_center.y + slope * (target_x - goal_center.x);
        direction->x = target_x - self->position.x;
        direction->y = target_y - self->position.y;
    }
    else{
        Vec2 goal_center;
        goal_center.x = 960 + 20;
        goal_center.y = CENTER_Y;
        float target_x = 960 - ( (960 - scene->ball->position.x) / (960 - CENTER_X) * 80 );
        float slope = (scene->ball->position.y - goal_center.y) / (scene->ball->position.x - goal_center.x);
        float target_y = goal_center.y + slope * (target_x - goal_center.x);
        direction->x = target_x - self->position.x;
        direction->y = target_y - self->position.y;
    }
}

void throw_in_make(struct Player *self, const struct Scene *scene){
    if (throw_in_flag == 1) {
        throw_in_flag = 0;
        if (self->team == 1){
            freeze_time_1[self->kit] = 30;
            x_to_kick = self->position.x - 100 + (rand() % (int)(PITCH_X + PITCH_W + 110 - self->position.x));
            y_to_kick = CENTER_Y + (rand() % 580) - 290;
        }
        else{
            freeze_time_2[self->kit] = 30;
            x_to_kick = self->position.x + 100 - (rand() % (int)(self->position.x - PITCH_X - 110));
            y_to_kick = CENTER_Y + (rand() % 580) - 290;            
        }
        set_ball_velocity(self, scene);
        return;
    }
}

void set_state(struct Player *self, const struct Scene *scene){
    if (self->team == 1){
        if (freeze_time_1[self->kit] > 0) {
            freeze_time_1[self->kit]--;
            self->state = IDLE;
            return;
        }
    }
    else{
        if (freeze_time_2[self->kit] > 0) {
            freeze_time_2[self->kit]--;
            self->state = IDLE;
            return;
        }        
    }

    if (((fabs(scene->ball->position.y - PITCH_Y - 5.0f) < 3.0f) || (fabs(scene->ball->position.y - PITCH_Y - PITCH_H + 5.0f) < 3.0f)) && (LengthVec2(scene->ball->position, self->position) < (BALL_RADIUS + PLAYER_RADIUS))){
        throw_in_flag = 1;        
        scene->ball->possessor = self;
        self->state = SHOOTING;
        return;
    }

    int* freeze_time_us;
    int* freeze_time_them;
    if (self->team == 1){
        freeze_time_us = freeze_time_1;
        freeze_time_them = freeze_time_2;
    }
    else{
        freeze_time_us = freeze_time_2;
        freeze_time_them = freeze_time_1;
    }


    if ((LengthVec2(scene->ball->position,self->position) < (BALL_RADIUS+PLAYER_RADIUS)) && scene->ball->possessor == NULL) scene->ball->possessor = self;
    if (freeze_time_us[self->kit] > 0) {
        freeze_time_us[self->kit]--;
        self->state = IDLE;
        return; 
    }
    if (scene->ball->possessor == self && freeze_time_us[self->kit] == -1) {
        for (int i = 0; i < PLAYER_COUNT; i++) {
            struct Player* opp = scene->second_team->players[i];
            if (LengthVec2(self->position, opp->position) < 30.0f) {
                freeze_time_them[opp->kit] = 150;
            }
        }
        freeze_time_us[self->kit] = 0;
    }

    self->state = MOVING;

    if (scene->ball->possessor == self) {
        check_pass(self, scene);
        if (self->team == 1){
            if (self->position.x > 750){
                if (rand() % 3 == 0){
                    x_to_kick = PITCH_W + PITCH_X;
                    y_to_kick = CENTER_Y + (rand() % 200) - 100;
                    self->state = SHOOTING;
                }
            }
        }
        else{
            if (self->position.x < 250){
                if (rand() % 3 == 0){
                    x_to_kick = PITCH_X;
                    y_to_kick = CENTER_Y + (rand() % 200) - 100;
                    self->state = SHOOTING;
                }
            }
            else{
                if (rand() % 6 == 0){
                    if (self->position.y > CENTER_Y)
                        y_to_kick = PITCH_Y + PITCH_H;
                    else
                        y_to_kick = PITCH_Y;
                    x_to_kick = self->position.x - 200;
                    self->state = SHOOTING;
                }
            }     
        }
    } 
    else if (scene->ball->possessor && scene->ball->possessor->team != self->team) {
        if (LengthVec2(self->position, scene->ball->position) < 30.0f) {
            self->state = INTERCEPTING;
            freeze_time_us[self->kit] = -1; 
        }
    }
}

void set_velocity_GK(struct Player *self, const struct Scene *scene){
    float max_speed = MAX_PLAYER_VELOCITY / (11.0f - (float)(self->talents.agility));
    Vec2 direction;
    float speed_rate = (float)(rand() % 4 + 7) / 10.0f;
    if (scene->ball->possessor == self){
        if (self->team == 1){
            direction.x = PITCH_X + PITCH_W - self->position.x;
            direction.y = CENTER_Y - self->position.y;
        }
        else{
            direction.x = PITCH_X - self->position.x;
            direction.y = CENTER_Y - self->position.y;            
        }
    }
    else{
        if (scene->ball->possessor == NULL){
            struct Team* team_to_check;
            if (self->team == 1) team_to_check = scene->first_team;
            else team_to_check = scene->second_team;
            float nearest_player_distance = 1000.0f;
            struct Player* nearest_player;
            for (int i = 0; i < PLAYER_COUNT; i++)
            {
                if (LengthVec2(team_to_check->players[i]->position, scene->ball->position) < nearest_player_distance){
                    nearest_player = team_to_check->players[i];
                    nearest_player_distance = LengthVec2(team_to_check->players[i]->position, scene->ball->position);
                }
            }
            if (nearest_player == self){
                direction.x = scene->ball->position.x - self->position.x;
                direction.y = scene->ball->position.y - self->position.y;
            }
            else{
                set_dir_gk(self, scene, &direction);
            }
        }
        else{
            if (self->team == 1){
                if ((scene->ball->possessor->team == 1) || ((scene->ball->possessor->team == 2) && (scene->ball->position.x > CENTER_X))){
                    direction.x = ((float)( rand() % 40 + 80 ) - self->position.x);
                    direction.y = CENTER_Y - self->position.y;
                }
                else {
                    set_dir_gk(self, scene, &direction);
                }
            }
            else{
                if ((scene->ball->possessor->team == 2) || ((scene->ball->possessor->team == 1) && (scene->ball->position.x < CENTER_X))){
                    direction.x = ((float)( -(rand() % 40) + 920 ) - self->position.x);
                    direction.y = CENTER_Y - self->position.y;
                }
                else {
                    set_dir_gk(self, scene, &direction);
                }
            }
        }
    }
    float size = sqrt(direction.x * direction.x + direction.y * direction.y);
    direction.x = direction.x / size;
    direction.y = direction.y / size;
    self->velocity.x = speed_rate*max_speed * direction.x;
    self->velocity.y = speed_rate*max_speed * direction.y;
    if ((scene->ball->possessor == self) && (goal_kick_flag == 0)){
        scene->ball->position.x = self->position.x + direction.x * (BALL_RADIUS + PLAYER_RADIUS);
        scene->ball->position.y = self->position.y + direction.y * (BALL_RADIUS + PLAYER_RADIUS);
    }

    if (self->team == 1){
        if (self->position.x < 40)
            self->position.x = 40;
        if (self->position.x > 120)
            self->position.x = 120;
    }

    if (self->team == 2){
        if (self->position.x > 960)
            self->position.x = 960;
        if (self->position.x < 880)
            self->position.x = 880;
    }
    if (self->position.y > CENTER_Y + 100)
        self->position.y = CENTER_Y + 100;
    if (self->position.y < CENTER_Y - 100)
        self->position.y = CENTER_Y - 100;
}

void set_velocity(struct Player *self, const struct Scene *scene, int x_pos, int y_pos){
    int *current_freeze_array = (self->team == 1) ? freeze_time_1 : freeze_time_2;
    if (current_freeze_array[self->kit] > 0) {
        self->velocity.x = 0;
        self->velocity.y = 0;
        return; 
    }
        float max_speed = MAX_PLAYER_VELOCITY / (11.0f - (float)(self->talents.agility));
        int flag = 0;
        Vec2 direction;
        float speed_rate = (float)(rand() % 4 + 7) / 10.0f;
        if ((self->position.x < PITCH_X) || (self->position.x > PITCH_X + PITCH_W)){
            direction.x = CENTER_X - self->position.x;
            direction.y = CENTER_Y - self->position.y;  
        }
        else if ((self->position.y < PITCH_Y) || (self->position.y > PITCH_Y + PITCH_H)){
            direction.x = CENTER_X - self->position.x;
            direction.y = CENTER_Y - self->position.y; 
        }
        else{
            if (scene->ball->possessor == self){
                flag = 1;
                if (self->team == 1){
                    direction.x = PITCH_X + PITCH_W - self->position.x;
                    direction.y = CENTER_Y - self->position.y;
                }
                else{
                    direction.x = PITCH_X - self->position.x;
                    direction.y = CENTER_Y - self->position.y;            
                }
            }
            else{
                if (scene->ball->possessor == NULL){
                    struct Team* team_to_check;
                    if (self->team == 1) team_to_check = scene->first_team;
                    else team_to_check = scene->second_team;
                    float nearest_player_distance = 1000.0f;
                    struct Player* nearest_player;
                    for (int i = 0; i < PLAYER_COUNT; i++)
                    {
                        if (LengthVec2(team_to_check->players[i]->position, scene->ball->position) < nearest_player_distance){
                            if (i != 3){
                                nearest_player = team_to_check->players[i];
                                nearest_player_distance = LengthVec2(team_to_check->players[i]->position, scene->ball->position);
                            }
                        }
                    }
                    if (nearest_player == self){
                        flag = 1;
                        direction.x = scene->ball->position.x - self->position.x;
                        direction.y = scene->ball->position.y - self->position.y;
                    }
                    else{
                        if (self->team == 1){
                            direction.x = team1_centroid_target.x;
                            direction.y = team1_centroid_target.y;
                        }
                        else{
                            direction.x = team2_centroid_target.x;
                            direction.y = team2_centroid_target.y;
                        }
                    }
                }
                else{
                    if (self->team == 1){
                        direction.x = team1_centroid_target.x;
                        direction.y = team1_centroid_target.y;
                    }
                    else{
                        direction.x = team2_centroid_target.x;
                        direction.y = team2_centroid_target.y;
                    }
                }
            }
        }
        float alpha = flag == 1 ? 1.0f : (float)(rand() % 3 + 4) / 10.0f;
        if (((self->kit == 4) || (self->kit == 5))
            && scene->ball->possessor
            && (scene->ball->possessor->team != self->team)
            && (((scene->ball->position.x > CENTER_X) && self->team == 2)
            || ((scene->ball->position.x < CENTER_X) && self->team == 1)))
        {
            alpha = 0.0f;
        }
        if ((scene->ball->possessor) && (scene->ball->possessor->team != self->team) && (LengthVec2(scene->ball->position, self->position) < 60)){
            direction.x = scene->ball->position.x - self->position.x;
            direction.y = scene->ball->position.y - self->position.y;
            alpha = 1.0f;
        }
        direction.x = alpha * direction.x + (1.0f - alpha) * (x_pos - self->position.x);
        direction.y = alpha * direction.y + (1.0f - alpha) * (y_pos - self->position.y);
        float size = sqrt(direction.x * direction.x + direction.y * direction.y);
        direction.x = direction.x / size;
        direction.y = direction.y / size;
        self->velocity.x = speed_rate*max_speed * direction.x;
        self->velocity.y = speed_rate*max_speed * direction.y;
        if (scene->ball->possessor == self){
            scene->ball->position.x = self->position.x + direction.x * (BALL_RADIUS + PLAYER_RADIUS);
            scene->ball->position.y = self->position.y + direction.y * (BALL_RADIUS + PLAYER_RADIUS);
        }
    
}



/* Team 1 movement logic */
void movement_logic_1_0(struct Player *self, const struct Scene *scene) {
    team1_centroid_current = (Vec2){0, 0};
    for (int i = 0; i < PLAYER_COUNT; i++)
    {
        team1_centroid_current.x += scene->first_team->players[i]->position.x;
        team1_centroid_current.y += scene->first_team->players[i]->position.y;
    }
    team1_centroid_current.x /= PLAYER_COUNT;
    team1_centroid_current.y /= PLAYER_COUNT;
    srand((unsigned int)time(NULL));
    float x_target;
    float y_target;
    int a, b, c;
    float A, B, C;
    if (scene->ball->last_team == self->team){
        a = rand() % 3 + 1;
        b = rand() % 3 + 5;
        c = 10 - a - b;
        A = (float)a / 10.0;
        B = (float)b / 10.0;
        C = (float)c / 10.0;
        x_target = A*(2*CENTER_X-team2_centroid_current.x) + B*scene->ball->position.x + C*(CENTER_X+60);
        y_target = A*(2*CENTER_Y-team2_centroid_current.y) + B*scene->ball->position.y + C*(CENTER_Y);
        team1_centroid_target.x = x_target - team1_centroid_current.x;
        team1_centroid_target.y = y_target - team1_centroid_current.y;
    }
    else{
        b = rand() % 3 + 5;
        c = 10 - b;
        float B = (float)b / 10.0;
        float C = (float)c / 10.0;
        x_target = B*scene->ball->position.x + C*(CENTER_X-100);
        y_target = B*scene->ball->position.y + C*(CENTER_Y);
        team1_centroid_target.x = x_target - team1_centroid_current.x;
        team1_centroid_target.y = y_target - team1_centroid_current.y;
    }
    int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team) ? CENTER_X + 200 : CENTER_X + 50; 

    set_velocity(self, scene, x_pos, CENTER_Y + 75);
}
void movement_logic_1_1(struct Player *self, const struct Scene *scene){
    int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X + 200 : CENTER_X + 50; 
    set_velocity(self, scene, x_pos, CENTER_Y - 75);
}
void movement_logic_1_2(struct Player *self, const struct Scene *scene){
    int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X + 120 : CENTER_X - 130; 
    set_velocity(self, scene, x_pos, (CENTER_Y + (float)(rand() % 200 -100)));
}
void movement_logic_1_3(struct Player *self, const struct Scene *scene) { set_velocity_GK(self, scene); }
void movement_logic_1_4(struct Player *self, const struct Scene *scene){
    if ((scene->ball->possessor) && (scene->ball->possessor->team != self->team) && (scene->ball->position.y > CENTER_Y) && (scene->ball->position.x < CENTER_X))
        set_velocity(self, scene, (PITCH_X + 40 +scene->ball->position.x)/2, (CENTER_Y+scene->ball->position.y)/2);
    else{
        int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X - 150 : CENTER_X - 350; 
        set_velocity(self, scene, x_pos, CENTER_Y + 100);
    }
}
void movement_logic_1_5(struct Player *self, const struct Scene *scene){
    if ((scene->ball->possessor) && (scene->ball->possessor->team != self->team) && (scene->ball->position.y <= CENTER_Y) && (scene->ball->position.x < CENTER_X))
        set_velocity(self, scene, (PITCH_X + 40 +scene->ball->position.x)/2, (CENTER_Y+scene->ball->position.y)/2);
    else{
        int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X - 150 : CENTER_X - 350; 
        set_velocity(self, scene, x_pos, CENTER_Y - 100);
    }
}

/* Team 2 movement logic */
void movement_logic_2_0(struct Player *self, const struct Scene *scene) {

    team2_centroid_current = (Vec2){0, 0};
    for (int i = 0; i < PLAYER_COUNT; i++)
    {
        team2_centroid_current.x += scene->second_team->players[i]->position.x;
        team2_centroid_current.y += scene->second_team->players[i]->position.y;
    }
    team2_centroid_current.x /= PLAYER_COUNT;
    team2_centroid_current.y /= PLAYER_COUNT;
    srand((unsigned int)time(NULL));
    float x_target;
    float y_target;
    int a, b, c;
    float A, B, C;
    if (scene->ball->last_team == self->team){
        a = rand() % 3 + 1;
        b = rand() % 3 + 5;
        c = 10 - a - b;
        A = (float)a / 10.0;
        B = (float)b / 10.0;
        C = (float)c / 10.0;
        x_target = A*(2*CENTER_X-team1_centroid_current.x) + B*scene->ball->position.x + C*(CENTER_X-60);
        y_target = A*(2*CENTER_Y-team1_centroid_current.y) + B*scene->ball->position.y + C*(CENTER_Y);
        team2_centroid_target.x = x_target - team2_centroid_current.x;
        team2_centroid_target.y = y_target - team2_centroid_current.y;
    }
    else{
        b = rand() % 3 + 5;
        c = 10 - b;
        float B = (float)b / 10.0;
        float C = (float)c / 10.0;
        x_target = B*scene->ball->position.x + C*(CENTER_X+100);
        y_target = B*scene->ball->position.y + C*(CENTER_Y);
        team2_centroid_target.x = x_target - team2_centroid_current.x;
        team2_centroid_target.y = y_target - team2_centroid_current.y;
    }

    int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X - 200 : CENTER_X - 50; 

    set_velocity(self, scene, x_pos, CENTER_Y + 75);
}
void movement_logic_2_1(struct Player *self, const struct Scene *scene){
    int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X - 200 : CENTER_X - 50; 
    set_velocity(self, scene, x_pos, CENTER_Y - 75);
}
void movement_logic_2_2(struct Player *self, const struct Scene *scene){
    int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X - 120 : CENTER_X + 130; 
    set_velocity(self, scene, x_pos, (CENTER_Y + (float)(rand() % 200 -100)));
}
void movement_logic_2_3(struct Player *self, const struct Scene *scene) { set_velocity_GK(self, scene); }
void movement_logic_2_4(struct Player *self, const struct Scene *scene){
    if ((scene->ball->possessor) && (scene->ball->possessor->team != self->team) && (scene->ball->position.y > CENTER_Y) && (scene->ball->position.x > CENTER_X))
        set_velocity(self, scene, (PITCH_W + PITCH_X -40 +scene->ball->position.x)/2, (CENTER_Y+scene->ball->position.y)/2);
    else{
        int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X + 150 : CENTER_X + 350; 
        set_velocity(self, scene, x_pos, CENTER_Y + 100);
    }
}
void movement_logic_2_5(struct Player *self, const struct Scene *scene){
    if ((scene->ball->possessor) && (scene->ball->possessor->team != self->team) && (scene->ball->position.y <= CENTER_Y) && (scene->ball->position.x > CENTER_X))
        set_velocity(self, scene, (PITCH_W + PITCH_X -40 +scene->ball->position.x)/2, (CENTER_Y+scene->ball->position.y)/2);
    else{
        int x_pos = (scene->ball->possessor && scene->ball->possessor->team == self->team)? CENTER_X + 150 : CENTER_X + 350; 
        set_velocity(self, scene, x_pos, CENTER_Y - 100);
    }
}

/* Team 1 shooting logic */
void shooting_logic_1_0(struct Player *self, const struct Scene *scene) {
    if (fabs(scene->ball->position.x - CENTER_X) < 1.0f && 
        fabs(scene->ball->position.y - CENTER_Y) < 1.0f &&
        fabs(scene->ball->velocity.x) < 0.1f &&
        fabs(scene->ball->velocity.y) < 0.1f) {
        kick_off_flag = 1;
        scene->ball->velocity.x = -200.0f;
        scene->ball->velocity.y = (float)(rand() % 400 - 200);
        freeze_time_1[0] = 20;
        return;
    }

    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }

    set_ball_velocity(self, scene);
}

void shooting_logic_1_1(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}
void shooting_logic_1_2(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}
void shooting_logic_1_3(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }

    if (goal_kick_flag == 1) {
        freeze_time_1[3] = 30;
        goal_kick_flag = 0;
        x_to_kick = CENTER_X;
        y_to_kick = CENTER_Y + (rand() % 500) - 250;
        set_ball_velocity(self, scene);
        return;
    }

    x_to_kick = CENTER_X;
    y_to_kick = CENTER_Y + (rand() % 500) - 250;
    set_ball_velocity(self, scene);
}
void shooting_logic_1_4(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}
void shooting_logic_1_5(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}

/* Team 2 shooting logic */
void shooting_logic_2_0(struct Player *self, const struct Scene *scene) {
    if (fabs(scene->ball->position.x - CENTER_X) < 1.0f && 
        fabs(scene->ball->position.y - CENTER_Y) < 1.0f &&
        fabs(scene->ball->velocity.x) < 0.1f &&
        fabs(scene->ball->velocity.y) < 0.1f) {
        kick_off_flag = 1;
        scene->ball->velocity.x = 200.0f;
        scene->ball->velocity.y = (float)(rand() % 400 - 200);
        freeze_time_2[0] = 20;
        return;
    } 

    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }

    set_ball_velocity(self, scene);
}

void shooting_logic_2_1(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}
void shooting_logic_2_2(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}
void shooting_logic_2_3(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    if (goal_kick_flag == 1) {
        freeze_time_2[3] = 30;
        goal_kick_flag = 0;
        x_to_kick = CENTER_X;
        y_to_kick = CENTER_Y + (rand() % 500) - 250;
        set_ball_velocity(self, scene);
        return;
    }

    x_to_kick = CENTER_X;
    y_to_kick = CENTER_Y + (rand() % 500) - 250;
    set_ball_velocity(self, scene);
}
void shooting_logic_2_4(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}
void shooting_logic_2_5(struct Player *self, const struct Scene *scene) {
    if (throw_in_flag == 1){
        throw_in_make(self, scene);
        return;
    }
    set_ball_velocity(self, scene);
}

/* Team 1 change_state logic */
void change_state_logic_1_0(struct Player *self, const struct Scene *scene) { 

    if (kick_off_flag == 1){
        kick_off_flag = 0;
        return;
    }

    if (freeze_time_1[0] > 0){
        freeze_time_1[0]--;
        self->state = IDLE;
        return;
    }


    if (((fabs(scene->ball->position.y - PITCH_Y - 5.0f) < 3.0f) || (fabs(scene->ball->position.y - PITCH_Y - PITCH_H + 5.0f) < 3.0f)) && (LengthVec2(scene->ball->position, self->position) < (BALL_RADIUS + PLAYER_RADIUS))){
        throw_in_flag = 1;        
        scene->ball->possessor = self;
        self->state = SHOOTING;
        return;
    }

        

    if ((LengthVec2(scene->ball->position,self->position) < (BALL_RADIUS+PLAYER_RADIUS)) && scene->ball->possessor == NULL)
        scene->ball->possessor = self;

    self->state = MOVING;

    if (scene->ball->possessor == self && freeze_time_1[self->kit] == -1) {
        for (int i = 0; i < PLAYER_COUNT; i++) {
            struct Player* opp = scene->second_team->players[i];
            if (LengthVec2(self->position, opp->position) < 30.0f) {
                freeze_time_2[opp->kit] = 150;
            }
        }
        freeze_time_1[self->kit] = 0;
    }




    if (scene->ball->possessor == self) {
        check_pass(self, scene);
        if (self->position.x > 750){
            if (rand() % 3 == 0){
                x_to_kick = PITCH_W + PITCH_X;
                y_to_kick = CENTER_Y + (rand() % 200) - 100;
                self->state = SHOOTING;
            }
        }
    } 
    else if (scene->ball->possessor && scene->ball->possessor->team != self->team) {
        if (LengthVec2(self->position, scene->ball->position) < 30.0f) {
            self->state = INTERCEPTING;
            freeze_time_1[self->kit] = -1; 
        }
    }
    
    
}

void change_state_logic_1_1(struct Player *self, const struct Scene *scene) { 
    set_state(self, scene);
}
void change_state_logic_1_2(struct Player *self, const struct Scene *scene) {
    set_state(self, scene);
}
void change_state_logic_1_3(struct Player *self, const struct Scene *scene) {

    if (freeze_time_1[self->kit] > 0) {
        freeze_time_1[self->kit]--;
        self->state = IDLE;
        return;
    }

    if ((fabs(scene->ball->position.x - (PITCH_X + 45.0f)) < 1.0f) && (fabs(scene->ball->position.y - CENTER_Y) < 1.0f) && (LengthVec2(scene->ball->position, self->position) < (BALL_RADIUS + PLAYER_RADIUS))){
        goal_kick_flag = 1;        
        scene->ball->possessor = self;
        self->state = SHOOTING;
        return;
    }

    if (scene->ball->possessor == self && goal_kick_flag == 0 && rand() % 3 == 0) {
        self->state = SHOOTING;
        return;
    }

    if (LengthVec2(scene->ball->position, self->position) < (BALL_RADIUS + PLAYER_RADIUS) && scene->ball->possessor == NULL)
    {
        scene->ball->possessor = self;
    }

    self->state = MOVING;
}
void change_state_logic_1_4(struct Player *self, const struct Scene *scene) {
    set_state(self, scene);
}
void change_state_logic_1_5(struct Player *self, const struct Scene *scene) {
    set_state(self, scene);
}

/* Team 2 change_state logic */
void change_state_logic_2_0(struct Player *self, const struct Scene *scene) {

    if (kick_off_flag == 1){
        kick_off_flag = 0;
        return;
    }

    if (freeze_time_2[0] > 0){
        freeze_time_2[0]--;
        self->state = IDLE;
        return;
    }

    if (((fabs(scene->ball->position.y - PITCH_Y - 5.0f) < 3.0f) || (fabs(scene->ball->position.y - PITCH_Y - PITCH_H + 5.0f) < 3.0f)) && (LengthVec2(scene->ball->position, self->position) < (BALL_RADIUS + PLAYER_RADIUS))){
        throw_in_flag = 1;        
        scene->ball->possessor = self;
        self->state = SHOOTING;
        return;
    }

    if ((LengthVec2(scene->ball->position,self->position) < (BALL_RADIUS+PLAYER_RADIUS)) && scene->ball->possessor == NULL)
        scene->ball->possessor = self;

    self->state = MOVING;

    if (scene->ball->possessor == self && freeze_time_2[self->kit] == -1) {
        for (int i = 0; i < PLAYER_COUNT; i++) {
            struct Player* opp = scene->first_team->players[i];
            if (LengthVec2(self->position, opp->position) < 30.0f) {
                freeze_time_1[opp->kit] = 150;
            }
        }
        freeze_time_2[self->kit] = 0;
    }

    if (scene->ball->possessor == self) {
        check_pass(self, scene);
        if (self->position.x < 250){
            if (rand() % 3 == 0){
                x_to_kick = PITCH_X;
                y_to_kick = CENTER_Y + (rand() % 200) - 100;
                self->state = SHOOTING;
            }
        }
    } 
    else if (scene->ball->possessor && scene->ball->possessor->team != self->team) {
        if (LengthVec2(self->position, scene->ball->position) < 30.0f) {
            self->state = INTERCEPTING;
            freeze_time_2[self->kit] = -1; 
        }
    }


    
}

void change_state_logic_2_1(struct Player *self, const struct Scene *scene) {
    set_state(self, scene);
}
void change_state_logic_2_2(struct Player *self, const struct Scene *scene) {
    set_state(self, scene);
}
void change_state_logic_2_3(struct Player *self, const struct Scene *scene) {

    if (freeze_time_2[self->kit] > 0) {
        freeze_time_2[self->kit]--;
        self->state = IDLE;
        return;
    }

    if ((fabs(scene->ball->position.x - (PITCH_X + PITCH_W - 45.0f)) < 1.0f) && (fabs(scene->ball->position.y - CENTER_Y) < 1.0f) && (LengthVec2(scene->ball->position, self->position) < (BALL_RADIUS + PLAYER_RADIUS))){
        goal_kick_flag = 1;        
        scene->ball->possessor = self;
        self->state = SHOOTING;
        return;
    }

    if (scene->ball->possessor == self && goal_kick_flag == 0 && rand() % 3 == 0) {
        self->state = SHOOTING;
        return;
    }
    if (LengthVec2(scene->ball->position, self->position) < (BALL_RADIUS + PLAYER_RADIUS) && scene->ball->possessor == NULL)
    {
        scene->ball->possessor = self;
    }

    self->state = MOVING;
}
void change_state_logic_2_4(struct Player *self, const struct Scene *scene) {
    set_state(self, scene);
}
void change_state_logic_2_5(struct Player *self, const struct Scene *scene) {
    set_state(self, scene);
}

/* -------------------------------------------------------------------------
 * Lookup tables for factory
 * ------------------------------------------------------------------------- */
static PlayerLogicFn team1_movement[6] = {
    movement_logic_1_0, movement_logic_1_1, movement_logic_1_2,
    movement_logic_1_3, movement_logic_1_4, movement_logic_1_5
};

static PlayerLogicFn team2_movement[6] = {
    movement_logic_2_0, movement_logic_2_1, movement_logic_2_2,
    movement_logic_2_3, movement_logic_2_4, movement_logic_2_5
};

static PlayerLogicFn team1_shooting[6] = {
    shooting_logic_1_0, shooting_logic_1_1, shooting_logic_1_2,
    shooting_logic_1_3, shooting_logic_1_4, shooting_logic_1_5
};

static PlayerLogicFn team2_shooting[6] = {
    shooting_logic_2_0, shooting_logic_2_1, shooting_logic_2_2,
    shooting_logic_2_3, shooting_logic_2_4, shooting_logic_2_5
};

static PlayerLogicFn team1_change_state[6] = {
    change_state_logic_1_0, change_state_logic_1_1, change_state_logic_1_2,
    change_state_logic_1_3, change_state_logic_1_4, change_state_logic_1_5
};

static PlayerLogicFn team2_change_state[6] = {
    change_state_logic_2_0, change_state_logic_2_1, change_state_logic_2_2,
    change_state_logic_2_3, change_state_logic_2_4, change_state_logic_2_5
};

/* -------------------------------------------------------------------------
 * Factory functions
 * ------------------------------------------------------------------------- */
PlayerLogicFn get_movement_logic(int team, int kit) {
    if (coach_both_teams) return team1_movement[kit];
    return (team == 1) ? team1_movement[kit] : team2_movement[kit];
}

PlayerLogicFn get_shooting_logic(int team, int kit) {
    if (coach_both_teams) return team1_shooting[kit];
    return (team == 1) ? team1_shooting[kit] : team2_shooting[kit];
}

PlayerLogicFn get_change_state_logic(int team, int kit) {
    if (coach_both_teams) return team1_change_state[kit];
    return (team == 1) ? team1_change_state[kit] : team2_change_state[kit];
}

/* -------------------------------------------------------------------------
 * TALENTS
 *  TODO 2: Replace these default values with your desired skill points.
 * ------------------------------------------------------------------------- */
/* Team 1 */
static struct Talents team1_talents[6] = {
    {1, 7, 3, 9}, //defence, agility, dribbling, shooting
    {1, 8, 3, 8},
    {1, 7, 4, 8},
    {5, 2, 3, 10},
    {2, 8, 2, 8},
    {2, 7, 3, 8},
};

/* Team 2 */
static struct Talents team2_talents[6] = {
    {1, 8, 3, 8},
    {1, 7, 3, 9},
    {1, 8, 3, 8},
    {5, 2, 3, 10},
    {2, 7, 3, 8},
    {2, 7, 2, 9},
};

struct Talents get_talents(int team, int kit) {
    if (coach_both_teams) return team1_talents[kit];
    return (team == 1) ? team1_talents[kit] : team2_talents[kit];
}


/* -------------------------------------------------------------------------
 * Positioning
 *  TODO 3: Decide players positions at kick-off.
 *        Players must stay on their half, outside the center circle.
 *        Keep in mind that the kick-off team's first player will automatically
 *             be placed at the center of the pitch.
 * ------------------------------------------------------------------------- */
/* Team 1 */
static struct Vec2 team1_positions[6] = {
    {400, CENTER_Y+100},
    {400, CENTER_Y-100},
    {250, CENTER_Y},
    {80, CENTER_Y},
    {150, CENTER_Y+150},
    {150, CENTER_Y-150},
};

/* Team 2 */
static struct Vec2 team2_positions[6] = {
    {600, CENTER_Y+100},
    {600, CENTER_Y-100},
    {750, CENTER_Y},
    {920, CENTER_Y},
    {850, CENTER_Y+150},
    {850, CENTER_Y-150},
};

struct Vec2 get_positions(int team, int kit) {
    return (team == 1) ? team1_positions[kit] : team2_positions[kit];
}
