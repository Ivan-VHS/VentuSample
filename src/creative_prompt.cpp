#include "creative_prompt.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <sstream>
#include <string_view>
namespace ventu { namespace {
bool validText(const std::string& v,std::size_t n,const char* f,std::string& e){
 if(v.empty()||v.size()>n){e=std::string(f)+" must contain 1.."+std::to_string(n)+" UTF-8 bytes.";return false;}return true;}
bool validateRecipe(const CreativePromptRecipe& r,std::string& e){
 if(!validText(r.concept,360u,"Concept",e)||!validText(r.mood,120u,"Mood",e)||
 !validText(r.sampleTexture,160u,"Sample texture",e)||!validText(r.drumFeel,160u,"Drum feel",e)||
 !validText(r.bassCharacter,160u,"Bass character",e)||!validText(r.arrangement,220u,"Arrangement",e))return false;
 if(r.energyPercent<0||r.energyPercent>100||r.swingAmountPercent<0||r.swingAmountPercent>100||
 r.gritPercent<0||r.gritPercent>100||r.punchPercent<0||r.punchPercent>100){e="Prompt recipe controls must stay inside 0..100.";return false;}return true;}
bool has(std::string s,std::string_view t){std::transform(s.begin(),s.end(),s.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});return s.find(t)!=std::string::npos;}
}
bool applyCreativePromptRecipe(const CreativePromptRecipe& r,Parameters& p,std::string& e){
 e.clear();if(!validateRecipe(r,e))return false;
 p.densityPercent=std::clamp(24+static_cast<int>(std::lround(r.energyPercent*.66)),24,90);
 p.swingPercent=std::clamp(50+static_cast<int>(std::lround(r.swingAmountPercent*.16)),50,66);
 p.gritPercent=r.gritPercent;p.saturationPercent=std::clamp(8+static_cast<int>(std::lround(r.gritPercent*.68)),8,76);
 p.livingTransientPunchPercent=r.punchPercent;p.livingWarmthPercent=std::clamp(16+static_cast<int>(std::lround(r.gritPercent*.58)),16,78);
 p.snareOffsetMs=std::clamp(18-static_cast<int>(std::lround(r.punchPercent*.16)),-2,18);p.microHumanize=true;
 p.vinylDust=has(r.sampleTexture,"vinyl")||has(r.sampleTexture,"dust")||has(r.sampleTexture,"tape")||has(r.sampleTexture,"cassette");
 if(p.vinylDust||has(r.sampleTexture,"soul")||has(r.sampleTexture,"chop")){p.sampler=Sampler::MPC3000XL;p.sourceChopSteps=has(r.sampleTexture,"micro")?16:8;}
 else{p.sampler=Sampler::MPC2500;p.sourceChopSteps=4;}
 if(has(r.sampleTexture,"brass"))p.timbre=Timbre::Brass;
 else if(has(r.sampleTexture,"bell")||has(r.sampleTexture,"glass"))p.timbre=Timbre::Bell;
 else if(has(r.sampleTexture,"organ"))p.timbre=Timbre::Organ;
 else if(has(r.sampleTexture,"string"))p.timbre=Timbre::Strings;
 else if(has(r.sampleTexture,"pluck"))p.timbre=Timbre::Pluck;// Preserve an explicit timbre selection when the texture brief is generic.
 p.tripletRolls=has(r.drumFeel,"trap")||has(r.drumFeel,"drill")||has(r.drumFeel,"roll");
 p.highPassHz=(has(r.bassCharacter,"sub")||has(r.bassCharacter,"808"))?28:36;
 p.lowPassHz=has(r.bassCharacter,"dark")?14500:18000;
 p.livingEnhancementEnabled=true;p.masteringEnabled=true;p.masteringNormalizeIntegratedLoudness=true;
 p.masteringTargetIntegratedLufs=-14.0;p.masteringMaxLoudnessGainDb=9.0;p.tpdfDither=true;return true;}
bool buildCreativePrompt(const CreativePromptRecipe& r,const Parameters& p,CreativePromptDocument& d,std::string& e){
 e.clear();if(!validateRecipe(r,e))return false;
 static constexpr std::array<const char*,12> keys{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 std::ostringstream o;o<<r.concept<<". Create an instrumental "<<toString(p.style)<<" hip-hop beat at "<<p.bpm
 <<" BPM in "<<toString(p.scale)<<", key "<<keys[static_cast<std::size_t>(std::clamp(p.rootNote,0,11))]
 <<", arranged for "<<p.bars<<" bars. Mood: "<<r.mood<<". Sample palette: "<<r.sampleTexture
 <<". Drum pocket: "<<r.drumFeel<<". Low end: "<<r.bassCharacter<<". Arrangement: "<<r.arrangement
 <<". Production intent: energy "<<r.energyPercent<<"%, swing "<<r.swingAmountPercent<<"%, grit "
 <<r.gritPercent<<"%, transient punch "<<r.punchPercent
 <<"%. Keep kick, snare and bass rhythmically decisive; preserve headroom and a controlled mono sub foundation.";
 d.positive=o.str();d.negative="No vocals or spoken words; no muddy low mids, uncontrolled sub-bass, clipped transients, harsh brittle hats, phasey stereo low end, accidental tempo or key changes, random meter changes, abrupt unfinished ending, or excessive reverb masking the drum pocket.";
 if(d.positive.size()>4000u||d.negative.size()>1200u){e="Generated prompt exceeds its supported length.";d={};return false;}return true;}
} // namespace ventu
