#include <jni.h>
#include "generator.hpp"
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <string>
#include <stdexcept>

namespace {
std::string quote(const std::string& s) { std::ostringstream o; for (unsigned char c : s) { if (c == '\\"' || c == '\\\\') o << '\\\\' << static_cast<char>(c); else if (c < 0x20) o << ' '; else o << static_cast<char>(c); } return o.str(); }
ventu::Style styleFrom(const std::string& s) { if(s=="BoomBap")return ventu::Style::BoomBap; if(s=="HarlemDipTrap")return ventu::Style::HarlemDipTrap; if(s=="GUnit")return ventu::Style::GUnit; if(s=="ModernTrap")return ventu::Style::ModernTrap; if(s=="BoomTrap")return ventu::Style::BoomTrap; return ventu::Style::EastCoast; }
}
extern "C" JNIEXPORT jstring JNICALL Java_org_ivanvhs_ventusample_mobile_NativeRenderer_renderNative(JNIEnv* env,jobject,jstring style,jint bpm,jint seed,jint bars,jstring output) {
 const char* styleChars=env->GetStringUTFChars(style,nullptr); const char* outputChars=env->GetStringUTFChars(output,nullptr); if(!styleChars||!outputChars){if(styleChars)env->ReleaseStringUTFChars(style,styleChars);if(outputChars)env->ReleaseStringUTFChars(output,outputChars);return env->NewStringUTF("{\"ok\":false,\"error\":\"JNI_STRING_FAILURE\"}");}
 std::string error; std::string result; try {
  ventu::Parameters p; p.style=styleFrom(styleChars); p.target=ventu::Target::FullLoop; p.bpm=bpm; p.seed=seed; p.bars=bars; p.variations=1; p.sampleRate=44100; p.exportMidi=false;
  error=ventu::validate(p); if(!error.empty()) throw std::runtime_error(error);
  const auto audio=ventu::render(p,0); if(audio.samples.empty()||audio.frames()==0)throw std::runtime_error("ENGINE_RETURNED_EMPTY_AUDIO");
  const auto stats=ventu::measure(audio); if(!std::isfinite(stats.peak)||!std::isfinite(stats.rms))throw std::runtime_error("INVALID_AUDIO_METRICS");
  std::filesystem::path path(outputChars); std::filesystem::create_directories(path.parent_path());
  if(!ventu::writeWave(path,audio,error))throw std::runtime_error(error.empty()?"WAV_EXPORT_FAILED":error);
  std::ostringstream json; json<<std::setprecision(8)<<"{\"ok\":true,\"path\":\""<<quote(path.string())<<"\",\"frames\":"<<audio.frames()<<",\"sample_rate\":"<<audio.sampleRate<<",\"peak\":"<<stats.peak<<",\"rms\":"<<stats.rms<<",\"seed\":"<<p.seed<<",\"bpm\":"<<p.bpm<<",\"bars\":"<<p.bars<<"}"; result=json.str();
 } catch(const std::exception& e){result="{\"ok\":false,\"error\":\""+quote(e.what())+"\"}";} catch(...){result="{\"ok\":false,\"error\":\"NATIVE_RENDER_UNKNOWN_FAILURE\"}";}
 env->ReleaseStringUTFChars(style,styleChars);env->ReleaseStringUTFChars(output,outputChars);return env->NewStringUTF(result.c_str());
}
