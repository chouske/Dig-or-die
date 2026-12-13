# Dig or Die
A singleplayer and online multiplayer game made with c/c++, sdl3, and enet
## About
Dig or die portfolio project game that I have made in c/c++ with the SDL3 game library. It originated from a prototyping class in college where we literally drew a one page image of a game idea.
The game can either be played offline(with AI opponents) or online by running the server program and then joining with a client.


The goal of the game is to race underground. However, you do not control your player like a normal game(unless you use the AWSD developer controls). To go to a block, you must press the arrow key that is on that block. Sometimes, a block will take multiple hits to break and travel to, and for each time you do one of the multiple hits needed, the key needed for the next hit will randomly change.
Worlds generate randomly and some blocks are unbreakable so you have to navigate your way to the lava at the bottom of the world to win. 
## How to run/play
Run multiplayer.exe, and also run server.exe if you want to host a server. Go to either singleplayer(top left) to play with AI, or the start button to play multiplayer. Enter the IP address that the server is hosted without the port(which is 1234) 
and then you will load in. The first player to join can choose when the game starts once there are two or more players in the lobby. The server does not need to be restarted after every match and if players leave it will reset itself automatically. 

![A dig or die match in progress](images/gameplay.png)
