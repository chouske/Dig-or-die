#pragma once
#include <enet/enet.h>
#include <cstdlib> 
#include <vector>
using namespace std;
enum MoveResult {
    MOVE_BLOCKED,
    MOVE_SUCCESS_BLOCK,
    MOVE_SUCCESS_UNDERGROUND,
    MOVE_MULTI_HIT
};
enum MoveDirection {
    MOVE_UP = 0,
    MOVE_RIGHT = 1,
    MOVE_DOWN = 2,
    MOVE_LEFT = 3
};
enum MsgType : uint8_t {
    MSG_PLAYER_ID = 0,
    MSG_STATE = 1,
    MSG_BEGIN = 2,
    MSG_COUNTDOWN = 3
};
enum ClientMsg : uint8_t {
    CMSG_MOVE = 0,
    CMSG_START = 1
};
struct FlyingArrow {
    float x, y, dx, dy;
    Uint64 startTime;   
    SDL_Texture *whichKey;
};
inline bool inBounds(int x, int y, int minX, int maxX, int minY, int maxY) {
    return ((x >= minX) && (x < maxX) && (y >= minY) && (y < maxY));
}
inline int getRandom(int lower, int upper){
    return (rand() % (upper+1-lower)) + lower;
}
inline void sendPacket(ENetHost *host, const vector<uint8_t> &msg, ENetPeer *peer = nullptr){
    ENetPacket *packet = enet_packet_create(msg.data(), msg.size(), ENET_PACKET_FLAG_RELIABLE);
    if(peer == nullptr){
        enet_host_broadcast(host, 0, packet);
    }
    else{
        enet_peer_send (peer, 0, packet);
    }
    enet_host_flush(host);
}