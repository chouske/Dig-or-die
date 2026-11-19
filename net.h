#pragma once
#include <iostream>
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
inline void enetSetup(ENetHost *&client){
    if (enet_initialize () != 0)
    {
        fprintf (stderr, "An error occurred while initializing ENet.\n");
        exit(EXIT_FAILURE);
    }
    client = enet_host_create(NULL, 1, 2, 0, 0);
    if (client == NULL)
    {
        fprintf (stderr, "An error occurred while trying to create an ENet client host.\n");
        exit (EXIT_FAILURE);
    }
}
inline void enetConnect(ENetHost *&client, ENetPeer *&peer){
    ENetEvent netEvent;
    ENetAddress address;
    enet_address_set_host(&address, "127.0.0.1");
    address.port = 1234;
    peer = enet_host_connect (client, &address, 2, 0);    
    if (peer == NULL)
    {
        fprintf (stderr, "No available peers for initiating an ENet connection.\n");
        exit (EXIT_FAILURE);
    }
    if (enet_host_service (client, &netEvent, 5000) > 0 &&
        netEvent.type == ENET_EVENT_TYPE_CONNECT)
    {
        puts ("Connection to server succeeded.");
    }
    else
    {
        enet_peer_reset (peer);
        puts ("Connection to server failed.");
    }
}