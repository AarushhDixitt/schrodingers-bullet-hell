// The announcer on a Mac, which has a voice of its own. Finding the voices takes a moment the first time, so everything
// happens on a queue beside the game. The other systems: speech.cpp
#include "sound/sound.h"
#include "core/base.h"
#include "meta/settings.h"
#import <AVFoundation/AVFoundation.h>

namespace sound {
static dispatch_queue_t line() { static dispatch_queue_t q = dispatch_queue_create("announcer", DISPATCH_QUEUE_SERIAL); return q; }
static AVSpeechSynthesizer* speaker; // only the queue touches it

static NSArray<AVSpeechSynthesisVoice*>* english() { // a Mac has close to two hundred voices, most of them for other languages
  NSMutableArray* v = [NSMutableArray array];
  for (AVSpeechSynthesisVoice* x in [AVSpeechSynthesisVoice speechVoices]) if ([x.language hasPrefix:@"en"]) [v addObject:x];
  return v;
}
vector<string> voices() {
  vector<string> v;
  @autoreleasepool { for (AVSpeechSynthesisVoice* x in english()) if (string name = x.name.UTF8String; std::find(v.begin(), v.end(), name) == v.end()) v.push_back(name); }
  return v;
}
void speak(const string& text) {
  NSString* words = [NSString stringWithUTF8String:text.c_str()]; NSString* want = [NSString stringWithUTF8String:settings.voiceName.c_str()];
  const float volume = float(clamp(settings.vol * 0.9, 0, 1)); if (!words) return;
  dispatch_async(line(), ^{
    if (!speaker) speaker = [[AVSpeechSynthesizer alloc] init];
    AVSpeechUtterance* say = [AVSpeechUtterance speechUtteranceWithString:words]; AVSpeechSynthesisVoice* voice = nil;
    if (want.length) for (AVSpeechSynthesisVoice* x in english()) if ([x.name isEqualToString:want]) { voice = x; break; }
    say.voice = voice ? voice : [AVSpeechSynthesisVoice voiceWithLanguage:@"en-US"]; say.volume = volume; say.pitchMultiplier = 0.85f; // a little deeper than usual
    [speaker stopSpeakingAtBoundary:AVSpeechBoundaryImmediate]; [speaker speakUtterance:say];
  });
}
void hush() { dispatch_sync(line(), ^{ [speaker stopSpeakingAtBoundary:AVSpeechBoundaryImmediate]; speaker = nil; }); }
}
