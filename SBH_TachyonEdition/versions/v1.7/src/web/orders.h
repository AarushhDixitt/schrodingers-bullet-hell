// The browser version's sound. A browser gives a page one thread, and a picture that takes long would leave a gap in the
// sound. So the sound is a program of its own there (sound.wasm), which runs in a worker beside the game:
//
//   game.wasm --orders--> sound.wasm in a worker (tools/web/worker.js) --blocks of sound--> the speakers (tools/web/speaker.js)
//
// far.cpp stands in for the mixer and the orchestra inside the game: it only passes orders on. near.cpp is the other end: the
// real mixer and orchestra, the same code as on a PC. Both are built by the same compiler, so a Voice can be sent as its bytes.
#pragma once

namespace orders {
enum What : int {
  Play,      // bytes: a Voice, whose rec is the number of a Clip and not an address. a: in so many seconds
  Release,   // n: the tag, a: how quickly
  Duck,      // a: seconds
  Music,     // text: the song's id ("": silence). n: 1 for a boss, a: how it comes in. bytes: the mp3 or wav, if it is the player's own
  Follow,    // bytes: the Mood
  Clip,      // text: a file in data/sound/clips, n: its number from now on
  Everybody, // the whole orchestra gets ready
};
}
