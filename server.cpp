#include <enet/enet.h>
#include <SDL3/SDL.h>
#include <iostream>
#include "gamestate.h"
#include "world.h"
#include "config.h"
using namespace std;
Uint64 theTime = -1;
void handleRequest(GameState &state, ENetEvent &event){
    if(event.packet->data[0] == CMSG_START){
        theTime = SDL_GetTicks();
        return;
    }
    int playerID = event.packet->data[1];
    int keyDir = event.packet->data[2];
    SDL_Keycode k;
    if(keyDir == MOVE_UP) k = SDLK_W;
    else if(keyDir == MOVE_RIGHT) k = SDLK_D;
    else if(keyDir == MOVE_DOWN) k = SDLK_S;
    else if(keyDir == MOVE_LEFT) k = SDLK_A;
    handleMove(state, playerID, k);
}
void statepacket(vector<uint8_t> &toClient, GameState &state){
    toClient.push_back((uint8_t)MSG_STATE);
    toClient.push_back((uint8_t)state.players.size());
    for(int i = 0; i < state.players.size(); i++){
        toClient.push_back((uint8_t)state.players[i].x);
        toClient.push_back((uint8_t)state.players[i].y);
        toClient.push_back((uint8_t)state.players[i].dir);
    }
    for(int i = 0; i < TOTAL_Y; i++){
        for(int j = 0; j < TOTAL_X; j++){
            toClient.push_back((uint8_t)state.blocks[i][j].gettype());
        }
    }
    toClient.push_back((uint8_t)state.gameProgress);
    toClient.push_back((uint8_t)state.winner);
}
int main(void){
    int pID = 1;
    bool timerDone = false;
    ENetAddress address;
    ENetHost *server;
    address.host = ENET_HOST_ANY;
    address.port = 1234;
    srand(time(NULL));
    GameState state;
    resetGame(state);
    if (enet_initialize () != 0)
    {
        fprintf (stderr, "An error occurred while initializing ENet.\n");
        return EXIT_FAILURE;
    }
    server = enet_host_create(&address, 4, 2, 0, 0);
    if (server == NULL)
    {
        fprintf (stderr, "An error occurred while trying to create an ENet server host.\n");
        exit (EXIT_FAILURE);
    }
    int countDown = 3;
    int countTimes[] = {3000, 2000, 1000, 0}; 
    while(true){
        ENetEvent event;
        vector<uint8_t> toClient;
        if((pID != 1) && !timerDone && (theTime != -1) &&((SDL_GetTicks() - theTime) > countTimes[countDown])){   
            if(countDown-- != 0){
                toClient.push_back((uint8_t)MSG_COUNTDOWN);
                toClient.push_back((uint8_t)countDown);
                SDL_Log("count\n");
            } 
            else{
                toClient.push_back((uint8_t)MSG_BEGIN);
                SDL_Log("start\n");
                timerDone = true;
                state.gameProgress = PLAYING;
            }
            sendPacket(server, toClient);
        }
        while (enet_host_service(server, &event, 0) > 0) {
            switch (event.type) {
                case ENET_EVENT_TYPE_CONNECT:
                    { 
                        if((pID >= 5) || (state.gameProgress != START) || (countDown != 3)){//Can't join if it's full, already going, or countdown has started
                            enet_peer_disconnect_now(event.peer, 0);
                            break;
                        }
                        SDL_Log("Player Joined\n");
                        if(pID == 1){
                            //theTime = SDL_GetTicks();
                        }
                        else{
                            addPlayer(state);
                        }
                        event.peer->data = (void*)(uintptr_t)pID;
                        toClient.push_back((uint8_t)MSG_PLAYER_ID);
                        toClient.push_back((uint8_t)pID++);
                        sendPacket(server, toClient, event.peer); 
                        toClient.clear();
                        statepacket(toClient, state);
                        sendPacket(server, toClient);
                        break; 
                    }
                case ENET_EVENT_TYPE_RECEIVE:  
                {
                    handleRequest(state, event);
                    statepacket(toClient, state);
                    sendPacket(server, toClient);
                    enet_packet_destroy(event.packet);
                    if(state.gameProgress == WINNER){
                        for(size_t i = 0; i < server->peerCount; i++){
                            ENetPeer *p = &server->peers[i];
                            if(p->state == ENET_PEER_STATE_CONNECTED){
                                enet_peer_disconnect_later(p, 0);
                            }
                        }
                        resetGame(state);
                        pID = 1;
                        timerDone = false;
                        countDown = 3;
                        theTime = -1;
                        state.gameProgress = START; 
                    }
                    break;
                }
                case ENET_EVENT_TYPE_DISCONNECT://Player left game or forcible disconnect from disconnect/disconnect_later but not disconnect_now
                    {
                        int leftID = (int)(uintptr_t)event.peer->data;
                        event.peer->data = NULL;
                        if(leftID == 0) break; //DO NOT DO ANY DECREMENTING OF IDS IF REMOVING THE OLD PLAYERS FROM THE MATCH THAT JUST FINISHED 
                        if(state.players.size() == 1){//IF 1, RESET GAME, REMOVING FINAL PLAYER WHEN IT ALWAYS EXPECTS 1 BREAKS IT
                            resetGame(state);
                            pID = 1; timerDone = false; countDown = 3; theTime = -1;
                            state.gameProgress = START;
                            break;
                        }
                        if(state.gameProgress == START){
                            for(int i = leftID; i < state.players.size(); i++){//Fix player ids since somebody left the game
                                state.players[i].x--;
                            }
                        }
                        removePlayer(state, leftID);//Remove player from state.players
                        pID = state.players.size() + 1;//Confirms next player that joins will have the correct ID 
                        for(size_t i = 0; i < (server->peerCount); i++){//Needs to not do this DURING THE GAMEPLAY, to not change outfits.
                            ENetPeer *p = &server->peers[i];
                            if(p->state != ENET_PEER_STATE_CONNECTED) continue;
                            int id = (int)(uintptr_t)p->data;
                            if(id > leftID){
                                id--;
                                p->data = (void*)(uintptr_t)id;
                                vector<uint8_t> idMsg = { (uint8_t)MSG_PLAYER_ID, (uint8_t)id };
                                sendPacket(server, idMsg, p);
                            }
                        }
                        toClient.clear();
                        statepacket(toClient, state);
                        sendPacket(server, toClient);
                        break;
                    }
                default: break;
            }
        }
        SDL_Delay(1);
    }
    enet_host_destroy(server);
    atexit (enet_deinitialize);
    return 0;
}