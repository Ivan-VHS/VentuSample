#include "creative_prompt.hpp"
#include <cstdlib>
#include <iostream>
namespace { void require(bool ok,const char* m){if(!ok){std::cerr<<"FAILED: "<<m<<static_cast<char>(10);std::exit(EXIT_FAILURE);}}
void prompt(){ventu::CreativePromptRecipe r;ventu::Parameters p;p.style=ventu::Style::HarlemDipTrap;p.bpm=93;p.rootNote=5;p.bars=16;
ventu::CreativePromptDocument d;std::string e;require(ventu::buildCreativePrompt(r,p,d,e),"valid brief composes");
require(d.positive.find("Harlem Dip-Trap")!=std::string::npos,"genre is preserved");
require(d.positive.find("93 BPM")!=std::string::npos,"tempo is preserved");
require(d.positive.find("key F")!=std::string::npos,"key is preserved");
require(d.positive.find("16 bars")!=std::string::npos,"arrangement length is preserved");
require(d.negative.find("No vocals")!=std::string::npos,"negative prompt has guardrails");}
void mapping(){ventu::CreativePromptRecipe r;r.energyPercent=100;r.swingAmountPercent=100;r.gritPercent=72;r.punchPercent=100;
r.sampleTexture="Warm dusty vinyl soul chops";r.drumFeel="Drill rolls with swung trap hats";r.bassCharacter="Deep saturated mono sub and 808";
ventu::Parameters p;std::string e;require(ventu::applyCreativePromptRecipe(r,p,e),"recipe maps to generator");
require(p.densityPercent==90,"energy maps to density");require(p.swingPercent==66,"swing maps to groove");
require(p.gritPercent==72&&p.saturationPercent>8,"grit maps to saturation");
require(p.livingTransientPunchPercent==100,"punch maps to transient shaping");
require(p.vinylDust&&p.sampler==ventu::Sampler::MPC3000XL,"vinyl soul maps to dusty MPC sampler");
require(p.tripletRolls,"trap/drill selects rolls");require(p.highPassHz==28,"sub keeps low cutoff");}
void invalid(){ventu::CreativePromptRecipe r;r.punchPercent=101;ventu::Parameters p;auto before=p.densityPercent;std::string e;
require(!ventu::applyCreativePromptRecipe(r,p,e),"out-of-range controls are rejected");
require(!e.empty()&&p.densityPercent==before,"validation fails closed without mutation");r.punchPercent=90;r.concept.clear();
ventu::CreativePromptDocument d;require(!ventu::buildCreativePrompt(r,p,d,e),"empty concept is rejected");}}
int main(){prompt();mapping();invalid();std::cout<<"Ventu creative prompt tests passed."<<static_cast<char>(10);return EXIT_SUCCESS;}
