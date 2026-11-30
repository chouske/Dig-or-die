#include <enet/enet.h>
#include <SDL3/SDL.h>
#include <iostream>
#include "gamestate.h"
#include "world.h"
#include "config.h"
#include "util.h"
#include "net.h"
using namespace std;
Uint64 theTime = -1;
int pID = 1;
GameState state;
bool timerDone = false;
int countDown = 3;
ENetHost *server;
bool disconnecting = false;
void resetServer(){
    resetGame(state);
    pID = 1;
    timerDone = false;
    countDown = 3;
    theTime = -1;
    state.gameProgress = START;
}
void handleRequest(ENetEvent &event){
    if(event.packet->data[0] == CMSG_START){
        theTime = SDL_GetTicks();
        vector<uint8_t> toClient;
        toClient.push_back((uint8_t)MSG_COUNTDOWN);
        toClient.push_back((uint8_t)3);
        sendPacket(server, toClient);
        return;
    }
    int playerID = event.packet->data[1];
    int keyDir = event.packet->data[2];
    handleMove(state, playerID, keyDir);
}
void statepacket(vector<uint8_t> &toClient){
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
    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = 1234;
    srand(time(NULL));
    resetServer();
    enetSetup(server, &address, 4);
    int countTimes[] = {3000, 2000, 1000}; 
    while(true){
        ENetEvent event;
        if((pID != 1) && !timerDone && (theTime != -1) &&((SDL_GetTicks() - theTime) > countTimes[countDown-1])){//Start request recieved so update timer  
            vector<uint8_t> toClient;
            if(--countDown != 0){//Lower value before countdown is read
                toClient.push_back((uint8_t)MSG_COUNTDOWN);
                toClient.push_back((uint8_t)countDown);
            } 
            else{//Tell everyone the game has started
                toClient.push_back((uint8_t)MSG_BEGIN);
                timerDone = true;
                state.gameProgress = PLAYING;
            }
            sendPacket(server, toClient);
        }
        while (enet_host_service(server, &event, 0) > 0) {//Handle all messages from clients 
            vector<uint8_t> toClient;
            switch (event.type) {
                case ENET_EVENT_TYPE_CONNECT://A player has joined the server
                    { 
                        if((disconnecting == true) || (state.gameProgress != START)){
                            enet_peer_disconnect_later(event.peer, 0);
                            break;
                        }
                        cout << "Player Joined\n";
                        if(pID != 1){//When first player joins, don't add someone, world already defaultly has 1 player at the start
                            addPlayer(state);
                        }
                        event.peer->data = (void*)(uintptr_t)pID;
                        toClient.push_back((uint8_t)MSG_PLAYER_ID);//Give the newly joined player their ID
                        toClient.push_back((uint8_t)pID++);
                        sendPacket(server, toClient, event.peer); 
                        toClient.clear();
                        statepacket(toClient);//Send them the latest world state
                        sendPacket(server, toClient);
                        break; 
                    }
                case ENET_EVENT_TYPE_RECEIVE://A player has sent a move or requested to start the game  
                {
                    handleRequest(event);
                    statepacket(toClient);
                    sendPacket(server, toClient);
                    enet_packet_destroy(event.packet);
                    if(state.gameProgress == WINNER){//Did somebody win?
                        disconnecting = true;
                        for(int i = 0; i < server->peerCount; i++){
                            ENetPeer *p = &server->peers[i];
                            if(p->state == ENET_PEER_STATE_CONNECTED){
                                enet_peer_disconnect_later(p, 0);
                            }
                        }
                        resetServer();
                    }
                    break;
                }
                case ENET_EVENT_TYPE_DISCONNECT://Player left game or forcible disconnect from disconnect/disconnect_later but not disconnect_now
                    {
                        int dcID = (int)(uintptr_t)event.peer->data;
                        cout << "Player" << dcID <<  " is getting disconnected\n";
                        event.peer->data = NULL;//Remove player data
                        //if(dcID == 0) break; //Player that tried to join when match is fail, no more needed
                        if(state.players.size() == 1){//The last player in the lobby left, regardless of IDS, so reset the whole server
                            resetServer();
                            bool allGone = true;
                            for(int i = 0; i < (server->peerCount); i++){
                                ENetPeer *p = &server->peers[i];
                                if(p->state != ENET_PEER_STATE_DISCONNECTED){//Not all disconnections are done
                                    allGone = false;
                                    break;
                                }
                            }
                            if(allGone){
                                disconnecting = false;
                            }
                            break;
                        }
                        if(state.gameProgress == START){//Only modify their x positions if the game hasn't even started yet
                            for(int i = dcID; i < state.players.size(); i++){
                                state.players[i].x--;//Fix their x positions and move them to the left
                            }
                        }
                        if(state.gameProgress == START){
                            for(int i = 0; i < (server->peerCount); i++){//Needs to not do this DURING THE GAMEPLAY, to not change outfits.
                                ENetPeer *p = &server->peers[i];
                                if(p->state != ENET_PEER_STATE_CONNECTED) continue;//Only adjust data of currently connected players
                                int id = (int)(uintptr_t)p->data;
                                if(id > dcID){//All players to the right of player who got disconnected
                                    id--;
                                    p->data = (void*)(uintptr_t)id;//Update their new id
                                    vector<uint8_t> idMsg = { (uint8_t)MSG_PLAYER_ID, (uint8_t)id };
                                    sendPacket(server, idMsg, p);//Tell the client their new ID
                                }
                            }
                            cout << "Removed player " << dcID << "\n";
                            removePlayer(state, dcID);//Remove player from state.players, and fixes game ids of other ones
                            pID = state.players.size() + 1;//Confirms next player that joins will have the correct ID 
                        }
                        toClient.clear();
                        statepacket(toClient);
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