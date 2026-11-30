#pragma once
#include <iostream>
using namespace std;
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
inline void enetSetup(ENetHost *&client, ENetAddress *address, int players){
    if (enet_initialize () != 0)
    {
        cerr << "An error occurred while initializing ENet\n";
        exit(EXIT_FAILURE);
    }
    client = enet_host_create(address, players, 2, 0, 0);
    if (client == NULL)
    {
        cerr << "An error occurred while trying to create an ENet client host\n";
        exit (EXIT_FAILURE);
    }
}
inline void enetConnect(ENetHost *&client, ENetPeer *&peer, string ip){
    ENetEvent netEvent;
    ENetAddress address;
    enet_address_set_host(&address, ip.c_str());
    address.port = 1414;
    peer = enet_host_connect (client, &address, 2, 0);    
    if (peer == NULL)
    {
        cerr << "No available peers for initiating an ENet connection\n";
        exit (EXIT_FAILURE);
    }
    if (enet_host_service (client, &netEvent, 5000) > 0 &&
        netEvent.type == ENET_EVENT_TYPE_CONNECT)
    {
        cout << "Connection to server succeeded\n";
    }
    else
    {
        enet_peer_reset (peer);
        cout << "Connection to server failed\n";
    }
}