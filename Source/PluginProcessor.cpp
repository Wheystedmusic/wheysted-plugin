#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <juce_dsp/juce_dsp.h>

namespace
{
using Buffer = juce::AudioBuffer<float>;
constexpr double kPi = 3.141592653589793;
const float kGrad[5]   = { 0.15f, 0.35f, 0.55f, 0.75f, 0.95f };
const float kAnchor[5] = { 0.55f, 0.68f, 0.80f, 0.90f, 1.00f };
const double kRmsTarget[3] = { -7.5, -8.5, -8.2 }; // tearout dubstep riddim
// vowels OO OH AH EH EE
const double kVowels[5][2] = { {300,870},{570,840},{730,1090},{530,1840},{270,2290} };

struct StyleDef {
    int osc[5]; int vowel[5];
    float wet0, wet1; float shiftSeq[5]; float stretchSeq[5];
    float drive0, drive1, fold0, fold1, fmr0, fmr1, fmi0, fmi1, fg0, fg1;
    float pitch00, pitch01, pitch10, pitch11, tau, omix0, omix1, subGain;
};
// osc: 0 saw 1 fm-sine 2 square ; vowel index into kVowels
const StyleDef kStyles[3] = {
  // tearout
  { {0,0,1,1,1}, {1,1,2,2,3}, .35f,.75f, {25,-35,70,-55,135}, {1.02f,.96f,1.08f,.93f,1.16f},
    1.5f,2.6f, .04f,.18f, 1.5f,2.5f, .8f,2.2f, 3,6, 4,12, 0,-1, .04f, .15f,.40f, .92f },
  // dubstep (brostep)
  { {0,0,1,1,2}, {0,1,2,3,4}, .35f,.72f, {15,55,-30,70,-115}, {1.00f,1.05f,.97f,1.08f,.90f},
    1.4f,2.3f, 0,.05f, 2.0f,2.01f, 1.0f,2.4f, 4,7, 1.5f,5, 0,-.5f, .08f, .18f,.40f, .92f },
  // riddim
  { {2,2,2,2,2}, {0,1,1,2,2}, .38f,.70f, {10,-25,45,-40,90}, {.98f,.94f,1.00f,.92f,.88f},
    1.6f,2.4f, 0,.04f, 1.0f,1.99f, .6f,1.4f, 3,5, 1,4, -.5f,-1.8f, .05f, .20f,.42f, 1.08f },
};
const int kHitVowels[3][4] = { {1,2,3,2}, {0,2,3,4}, {0,1,2,1} };
const int kHitOsc[3][4]    = { {0,1,0,1}, {0,1,2,1}, {2,2,1,2} };
const double kHitOff[4]    = { 0.0, 0.18, 0.36, 0.09 };

struct Event { double start, decay; int hit; float gain; };
// 5 different rhythms per style, 2 bars @150bpm grid (scaled by BPM).
// Transcribed from prototype_v0.9 PATTERNS.
const std::vector<Event> kPatterns[3][5] = {
 { // tearout
  {{0,.38,0,1},{.4,.38,0,1},{.8,.38,1,.95f},{1.2,.38,0,1},{1.6,.38,0,1},{2.0,.38,1,.95f},{2.4,.38,0,1},{2.8,.11,2,1},{2.9,.11,2,.9f},{3.0,.11,3,.95f},{3.1,.11,2,1}},
  {{0,.55,0,1},{.8,.3,1,1},{1.0,.3,2,.9f},{1.2,.38,0,1},{1.6,.55,1,1},{2.4,.3,2,1},{2.6,.3,3,.9f},{2.8,.38,0,1}},
  {{0,.35,0,1},{.4,.25,1,.95f},{.6,.25,2,.9f},{.8,.35,0,1},{1.2,.35,3,1},{1.6,.35,1,1},{2.0,.25,2,.95f},{2.2,.25,3,.9f},{2.4,.35,0,1},{2.8,.11,2,1},{2.9,.11,3,.9f},{3.0,.11,2,.95f},{3.1,.11,3,1}},
  {{0,.7,0,1},{.8,.18,1,1},{1.0,.18,2,.9f},{1.2,.18,3,.95f},{1.6,.7,1,1},{2.4,.18,2,1},{2.6,.18,3,.9f},{2.8,.18,0,.95f},{3.0,.18,2,1}},
  {{0,.14,0,1},{.1,.14,1,.9f},{.2,.3,2,1},{.4,.35,3,1},{.8,.14,1,1},{.9,.3,0,.95f},{1.2,.35,2,1},{1.6,.14,3,1},{1.7,.14,0,.9f},{1.8,.3,1,1},{2.0,.35,2,1},{2.4,.14,0,1},{2.5,.14,2,.9f},{2.6,.3,3,1},{2.8,.11,1,1},{2.9,.11,3,.9f},{3.0,.11,0,.95f},{3.1,.11,2,1}},
 },
 { // dubstep
  {{0,.78,0,1},{.8,.78,1,1},{1.6,.78,0,1},{2.4,.78,1,1}},
  {{0,1.1,0,1},{1.2,.38,1,1},{1.6,1.1,2,1},{2.8,.38,3,1}},
  {{0,.55,0,1},{.6,.55,1,1},{1.2,.38,2,.95f},{1.6,.55,1,1},{2.2,.55,3,1},{2.8,.38,0,.95f}},
  {{0,.38,0,1},{.4,.38,1,.95f},{.8,.78,2,1},{1.6,.38,3,1},{2.0,.38,1,.95f},{2.4,.78,0,1}},
  {{0,.78,0,1},{.8,.78,1,1},{1.6,.38,2,1},{2.0,.38,3,.95f},{2.4,.38,1,1},{2.8,.38,0,.95f}},
 },
 { // riddim
  {{0,.24,0,1},{.267,.24,0,1},{.533,.24,0,1},{.8,.24,0,1},{1.067,.24,0,1},{1.333,.24,0,1},{1.6,.24,0,1},{1.867,.24,0,1},{2.133,.24,0,1},{2.4,.24,0,1},{2.667,.24,0,1},{2.933,.26,1,1}},
  {{0,.24,0,1},{.267,.24,0,1},{.8,.24,0,1},{1.067,.24,0,1},{1.333,.24,1,.95f},{1.6,.24,1,1},{1.867,.24,1,1},{2.4,.24,1,1},{2.667,.24,1,1},{2.933,.26,2,1}},
  {{0,.24,0,1},{.4,.24,1,.95f},{.667,.24,0,1},{.933,.24,2,.95f},{1.2,.24,1,1},{1.6,.24,0,1},{2.0,.24,2,.95f},{2.267,.24,1,1},{2.533,.24,3,.95f},{2.8,.3,2,1}},
  {{0,.22,0,1},{.267,.22,0,1},{.533,.22,0,1},{.8,.45,1,1},{1.333,.22,2,1},{1.6,.45,3,1},{2.133,.22,1,.95f},{2.4,.22,3,1},{2.933,.26,2,1}},
  {{0,.2,0,1},{.267,.2,1,1},{.533,.2,2,1},{.667,.2,3,1},{.933,.2,0,1},{1.2,.2,1,1},{1.333,.2,2,1},{1.6,.2,1,1},{1.867,.2,2,1},{2.133,.2,3,1},{2.267,.2,0,1},{2.533,.2,1,1},{2.8,.2,2,1},{2.933,.11,3,1},{3.04,.11,2,.9f},{3.147,.11,3,.95f}},
 },
};

float lerp (float a, float b, float t) { return a + (b - a) * t; }

// One-pole-ish biquad (RBJ) stereo processor, offline use.
struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0;
    double x1[2]={},x2[2]={},y1[2]={},y2[2]={};
    void set (double B0,double B1,double B2,double A0,double A1,double A2)
    { b0=B0/A0; b1=B1/A0; b2=B2/A0; a1=A1/A0; a2=A2/A0; }
    void lowpass (double sr, double fc, double q=0.7071)
    { fc=juce::jlimit(20.0,sr*0.45,fc); double w=2*kPi*fc/sr, al=std::sin(w)/(2*q), c=std::cos(w);
      set((1-c)/2,1-c,(1-c)/2,1+al,-2*c,1-al); }
    void highpass (double sr, double fc, double q=0.7071)
    { fc=juce::jlimit(20.0,sr*0.45,fc); double w=2*kPi*fc/sr, al=std::sin(w)/(2*q), c=std::cos(w);
      set((1+c)/2,-(1+c),(1+c)/2,1+al,-2*c,1-al); }
    void peak (double sr, double fc, double q, double gainDb)
    { fc=juce::jlimit(20.0,sr*0.45,fc); double A=std::pow(10.0,gainDb/40.0);
      double w=2*kPi*fc/sr, al=std::sin(w)/(2*q), c=std::cos(w);
      set(1+al*A,-2*c,1-al*A,1+al/A,-2*c,1-al/A); }
    float process (int ch, float x)
    { double y=b0*x+b1*x1[ch]+b2*x2[ch]-a1*y1[ch]-a2*y2[ch];
      x2[ch]=x1[ch]; x1[ch]=x; y2[ch]=y1[ch]; y1[ch]=y; return (float) y; }
    void processBuffer (Buffer& buf)
    { for (int ch=0;ch<buf.getNumChannels();++ch){ auto* d=buf.getWritePointer(ch);
        for (int i=0;i<buf.getNumSamples();++i) d[i]=process(ch,d[i]); } }
};

// Zero-phase 4th-order Butterworth (forward+backward), matching the Python
// prototype (scipy sosfiltfilt). Causal LP+HP summed to -172 dB at 120 Hz;
// this sums flat. Also makes monoBelow actually mono (audit P1-1/P1-3).
Buffer zeroPhase (const Buffer& in, double sr, double fc, bool high)
{
    Buffer o = in;
    for (int pass = 0; pass < 2; ++pass)
    {
        for (double q : { 0.541196, 1.306563 })
        { Biquad f; if (high) f.highpass (sr, fc, q); else f.lowpass (sr, fc, q); f.processBuffer (o); }
        for (int ch = 0; ch < o.getNumChannels(); ++ch)
        { auto* d = o.getWritePointer (ch); std::reverse (d, d + o.getNumSamples()); }
    }
    return o;
}
Buffer lpCopy (const Buffer& in, double sr, double fc) { return zeroPhase (in, sr, fc, false); }
Buffer hpCopy (const Buffer& in, double sr, double fc) { return zeroPhase (in, sr, fc, true); }

double rmsOf (const Buffer& b)
{ double s=0; long n=0;
  for (int ch=0;ch<b.getNumChannels();++ch){ auto* d=b.getReadPointer(ch);
    for (int i=0;i<b.getNumSamples();++i){ s+=(double)d[i]*d[i]; ++n; } }
  return n? std::sqrt(s/(double)n) : 0.0; }

// RMS loudness match + soft ceiling -0.3 dB (limiter), DC remove, edge fades.
Buffer loudness (Buffer y, double sr, double targetDb)
{
    const double ceil = std::pow (10.0, -0.3/20.0);
    const double target = std::pow (10.0, targetDb/20.0);
    for (int iter=0; iter<6; ++iter)
    {
        double r = rmsOf (y); if (r < 1e-9) break;
        double g = target / r;
        for (int ch=0; ch<y.getNumChannels(); ++ch)
        { auto* d=y.getWritePointer(ch);
          for (int i=0;i<y.getNumSamples();++i)
          { double v=d[i]*g; double a=std::abs(v);
            if (a>0.78) v=std::copysign(0.78+(ceil-0.78)*std::tanh((a-0.78)/(ceil-0.78)), v);
            d[i]=(float)v; } }
    }
    for (int ch=0; ch<y.getNumChannels(); ++ch)
    { auto* d=y.getWritePointer(ch); double mean=0;
      for (int i=0;i<y.getNumSamples();++i) mean+=d[i];
      mean/=juce::jmax(1,y.getNumSamples());
      int r=juce::jmin(y.getNumSamples()/2,(int)(0.004*sr));
      for (int i=0;i<y.getNumSamples();++i) d[i]-=(float)mean;
      for (int i=0;i<r;++i){ float g=(float)i/(float)r; d[i]*=g; d[y.getNumSamples()-1-i]*=g; } }
    return y;
}

void monoBelow (Buffer& y, double sr, double fc)
{
    if (y.getNumChannels()<2) return;
    Buffer low = lpCopy (y, sr, fc);
    for (int i=0;i<y.getNumSamples();++i)
    { float m=0.5f*(low.getSample(0,i)+low.getSample(1,i));
      y.setSample(0,i,y.getSample(0,i)-low.getSample(0,i)+m);
      y.setSample(1,i,y.getSample(1,i)-low.getSample(1,i)+m); }
}

// True SSB frequency shift via FFT analytic signal (offline). The old 31-tap
// Hilbert FIR left the image ~1 dB down at bass frequencies = ring modulation
// (audit P1-2); this measures >=60 dB image rejection.
Buffer freqShift (const Buffer& in, double sr, double shiftHz)
{
    const int n = in.getNumSamples();
    if (std::abs (shiftHz) < 1.0 || n < 2) return in;
    int order = 1; while ((1 << order) < n + 4096) ++order;
    const int size = 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<juce::dsp::Complex<float>> time ((size_t) size), freq ((size_t) size);
    Buffer out (in.getNumChannels(), n);
    for (int ch = 0; ch < in.getNumChannels(); ++ch)
    {
        std::fill (time.begin(), time.end(), juce::dsp::Complex<float>());
        for (int i = 0; i < n; ++i) time[(size_t) i] = { in.getSample (ch, i), 0.0f };
        fft.perform (time.data(), freq.data(), false);
        for (int k = 1; k < size / 2; ++k)        freq[(size_t) k] *= 2.0f;
        for (int k = size / 2 + 1; k < size; ++k) freq[(size_t) k] = {};
        fft.perform (freq.data(), time.data(), true);
        for (int i = 0; i < n; ++i)
        { const double ph = 2.0 * kPi * shiftHz * i / sr;
          out.setSample (ch, i, (float) (time[(size_t) i].real() * std::cos (ph)
                                       - time[(size_t) i].imag() * std::sin (ph))); }
    }
    return out;
}

// Varispeed warp: envelope pitching (st0 -> st1, tau) x stretch, reflect loop.
Buffer warpBuffer (const Buffer& in, double sr, float st0, float tau, float st1, float stretch)
{
    int n=in.getNumSamples(); Buffer out(in.getNumChannels(), n);
    std::vector<double> pos((size_t)n); double p=0;
    for (int i=0;i<n;++i){ double t=i/sr;
        double st=st1+(st0-st1)*std::exp(-t/juce::jmax(0.005,(double)tau));
        p+=std::pow(2.0,st/12.0)*stretch; pos[(size_t)i]=p; }
    double base=pos.empty()?0:pos[0];
    int L=juce::jmax(2,n); double period=2.0*(L-1);
    for (int ch=0;ch<in.getNumChannels();++ch)
    { auto* x=in.getReadPointer(ch); auto* o=out.getWritePointer(ch);
      for (int i=0;i<n;++i){ double pp=std::fmod(pos[(size_t)i]-base,period);
        if (pp<0) pp+=period; if (pp>L-1) pp=period-pp;
        int i0=(int)pp; int i1=juce::jmin(L-1,i0+1); double fr=pp-i0;
        o[i]=(float)(x[i0]*(1-fr)+x[i1]*fr); } }
    return out;
}
} // namespace

namespace
{
// Oscillator + FM layer following source envelope (single coherent voice).
Buffer oscillatorLayer (const Buffer& src, double sr, double f0, int osc,
                        float fmRatio, float fmIndex, float st0, float tau, float st1)
{
    int n=src.getNumSamples(); Buffer out(2,n); out.clear();
    // envelope follower on mono source
    std::vector<float> env((size_t)n); float e=0;
    float coef=(float)std::exp(-1.0/(0.04*sr));
    for (int i=0;i<n;++i){ float m=0.5f*(src.getSample(0,i)+src.getSample(1,i));
        e=juce::jmax(std::abs(m), e*coef); env[(size_t)i]=e; }
    float emax=0; for (auto v:env) emax=juce::jmax(emax,v);
    if (emax>0) for (auto& v:env) v/=emax;
    double phase=0;
    for (int i=0;i<n;++i)
    { double t=i/sr;
      double st=st1+(st0-st1)*std::exp(-t/juce::jmax(0.005,(double)tau));
      phase += 2*kPi*f0*std::pow(2.0,st/12.0)/sr;
      double y=0;
      if (osc==2)      { for (int k=1;k<40;k+=2){ if (k*f0>8000) break;
                           y+=std::sin(k*phase)/std::pow((double)k,0.75); } }
      else if (osc==0) { for (int k=1;k<40;++k){ if (k*f0>8000) break;
                           y+=std::sin(k*phase)/std::pow((double)k,0.85); } }
      else             { y=std::sin(phase)+0.35*std::sin(2*phase)+0.15*std::sin(3*phase); }
      double idx=fmIndex*(0.55+0.45*std::exp(-t/0.5));
      y=0.7*y+0.6*std::sin(phase+idx*std::sin(fmRatio*phase));
      float v=(float)(y*env[(size_t)i]);
      out.setSample(0,i,v); out.setSample(1,i,v); }
    out=hpCopy(out,sr,110); out=lpCopy(out,sr,3200);
    return out;
}

double subBandDb (const Buffer& y, double sr)
{ Buffer low=lpCopy(y,sr,120); double r=rmsOf(low), t=rmsOf(y);
  return 20*std::log10((r+1e-12)/(t+1e-12)); }

Buffer ensureSub (Buffer y, double sr, double f0)
{
    if (subBandDb(y,sr) >= -5.0) return y;
    double fsub=juce::jlimit(30.0,90.0,f0);
    int n=y.getNumSamples(); double base=rmsOf(y);
    std::vector<float> env((size_t)n); float e=0;
    float coef=(float)std::exp(-1.0/(0.04*sr));
    for (int i=0;i<n;++i){ float m=0.5f*(y.getSample(0,i)+y.getSample(1,i));
        e=juce::jmax(std::abs(m),e*coef); env[(size_t)i]=e; }
    float emax=0; for (auto v:env) emax=juce::jmax(emax,v);
    if (emax>0) for (auto& v:env) v/=emax;
    for (double gain : {0.4,0.7,1.0,1.4,1.9,2.6})
    { Buffer cand=y;
      for (int i=0;i<n;++i){ float s=(float)(std::sin(2*kPi*fsub*i/sr)*env[(size_t)i]*gain*base);
          cand.addSample(0,i,s); cand.addSample(1,i,s); }
      y=cand; if (subBandDb(y,sr) >= -3.5) break; }
    return y;
}

Buffer sliceHit (const Buffer& hitSrc, double sr, double offsetSec)
{
    int n=hitSrc.getNumSamples(); int off=(int)(offsetSec*sr);
    Buffer out(2,n);
    for (int i=0;i<n;++i){ int idx=off+i;
        // reflect-tile
        int period=2*juce::jmax(1,n-1); int pp=idx%period; if (pp>=n) pp=period-pp;
        out.setSample(0,i,hitSrc.getSample(0,pp));
        out.setSample(1,i,hitSrc.getSample(1,pp)); }
    return out;
}

juce::String bufferToBase64 (const Buffer& b)
{
    juce::MemoryBlock mb;
    int n=b.getNumSamples(); int ch=b.getNumChannels();
    mb.append(&n,sizeof(n)); mb.append(&ch,sizeof(ch));
    for (int c=0;c<ch;++c) mb.append(b.getReadPointer(c),(size_t)n*sizeof(float));
    return mb.toBase64Encoding();
}
Buffer bufferFromBase64 (const juce::String& s)
{
    juce::MemoryBlock mb; if (!mb.fromBase64Encoding(s) || mb.getSize()<8) return {};
    auto* p=(const char*)mb.getData(); int n=0,ch=0;
    std::memcpy(&n,p,sizeof(n)); std::memcpy(&ch,p+sizeof(n),sizeof(ch));
    if (n<=0||n>20000000||ch<1||ch>2) return {};
    if (mb.getSize() < 8+(size_t)n*(size_t)ch*sizeof(float)) return {};
    Buffer b(ch,n); const char* src=p+8;
    for (int c=0;c<ch;++c){ std::memcpy(b.getWritePointer(c),src,(size_t)n*sizeof(float));
        src+=(size_t)n*sizeof(float); }
    if (ch==1){ Buffer st(2,n); st.copyFrom(0,0,b,0,0,n); st.copyFrom(1,0,b,0,0,n); return st; }
    return b;
}
} // namespace

RoidedAudioProcessor::RoidedAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    formatManager.registerBasicFormats();
    statusText = "Drop a bass to start";
}

juce::AudioProcessorValueTreeState::ParameterLayout
RoidedAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto f=[&](const char* id,const char* name,float lo,float hi,float def,float step=0.01f){
        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id,1},name,juce::NormalisableRange<float>(lo,hi,step),def)); };
    auto i=[&](const char* id,const char* name,int lo,int hi,int def){
        p.push_back(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID{id,1},name,lo,hi,def)); };
    auto b=[&](const char* id,const char* name,bool def){
        p.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{id,1},name,def)); };
    i("style","Style",0,2,0);            // 0 tearout 1 dubstep 2 riddim
    i("mode","Mode",0,1,0);              // 0 one-shot 1 loop
    f("bpm","BPM",60,220,150,0.1f);  b("bpmSync","BPM Sync",true);
    i("rootNote","Root Note",24,84,60);  // C3 = 60
    f("pitchHz","Pitch Hz",-500,500,0,1); b("pitchOn","Pitch On",false);
    f("cmbFreq","CMB Freq",40,4000,800,1); b("cmbOn","CMB On",false);
    b("subMonoOn","Sub Mono On",true);
    f("stretch","Stretch %",25,200,100,1); b("stretchOn","Stretch On",false);
    f("attack","Attack ms",0,500,5,0.1f);
    f("decay","Decay ms",10,2000,280,1);
    f("sustain","Sustain %",0,100,70,1);
    f("release","Release ms",10,2000,180,1);
    return { p.begin(), p.end() };
}

void RoidedAudioProcessor::prepareToPlay (double sampleRate, int)
{ currentSampleRate = sampleRate;
  for (auto& v : voices) v = Voice();
  limGain = 1.0f; previewPending = false; }

bool RoidedAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

double RoidedAudioProcessor::effectiveBpm() const
{
    if (param("bpmSync") > 0.5f && hostBpm.load() > 20.0) return hostBpm.load();
    return juce::jlimit (60.0, 220.0, (double) param("bpm"));
}

bool RoidedAudioProcessor::loadOriginalFile (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr) { statusText = "Unsupported file: " + file.getFileName(); return false; }
    double seconds = (double) reader->lengthInSamples / reader->sampleRate;
    if (seconds < 0.05 || seconds > 60.0) { statusText = "File too short/long"; return false; }
    int n = (int) juce::jmin ((juce::int64) reader->lengthInSamples,
                               (juce::int64) (reader->sampleRate * 12.0));
    Buffer raw (juce::jmin (2, (int) reader->numChannels), n);
    reader->read (&raw, 0, n, 0, true, raw.getNumChannels() > 1);
    Buffer stereo (2, n);
    stereo.copyFrom (0, 0, raw, 0, 0, n);
    stereo.copyFrom (1, 0, raw, raw.getNumChannels() > 1 ? 1 : 0, 0, n);
    // resample to host SR (linear; generation chain is robust to it)
    if (std::abs (reader->sampleRate - currentSampleRate) > 1.0)
    {
        int outN = (int) (n * currentSampleRate / reader->sampleRate);
        Buffer rs (2, outN);
        for (int ch=0; ch<2; ++ch)
            for (int i2=0; i2<outN; ++i2)
            { double src = i2 * reader->sampleRate / currentSampleRate;
              int i0=(int)src; int i1=juce::jmin(n-1,i0+1); double fr=src-i0;
              rs.setSample(ch,i2,(float)(stereo.getSample(ch,i0)*(1-fr)+stereo.getSample(ch,i1)*fr)); }
        stereo = rs;
    }
    // crash guard: sanitize
    for (int ch=0; ch<2; ++ch){ auto* d=stereo.getWritePointer(ch);
        for (int i2=0;i2<stereo.getNumSamples();++i2)
            if (! std::isfinite(d[i2])) d[i2]=0.0f; }
    {
        const juce::ScopedLock sl (stateLock);
        original = stereo;
    }
    statusText = "Loaded " + file.getFileName();
    generate (false);
    return true;
}

Buffer RoidedAudioProcessor::segmentHit (double seconds) const
{
    double sr = currentSampleRate;
    int n = (int) (seconds * sr);
    Buffer out (2, n); out.clear();
    if (! hasOriginal()) return out;
    int total = original.getNumSamples();
    float peak = original.getMagnitude (0, total);
    int start = 0;
    for (int i=0;i<total;++i)
        if (std::abs (original.getSample (0,i)) > 0.08f*peak) { start = juce::jmax (0, i-(int)(0.005*sr)); break; }
    for (int i=0;i<n;++i)
    { int idx = start + i;
      if (idx < total) { out.setSample(0,i,original.getSample(0,idx));
                         out.setSample(1,i,original.getSample(1,idx)); }
      else if (seconds > 1.6) { // reflect-tile long segments
          int period = 2*juce::jmax(1,total-1); int pp=(idx-start)%period;
          if (pp>=total) pp=period-pp;
          out.setSample(0,i,original.getSample(0,pp));
          out.setSample(1,i,original.getSample(1,pp)); } }
    int r=(int)(0.09*sr), a=(int)(0.003*sr);
    for (int ch=0;ch<2;++ch){ auto* d=out.getWritePointer(ch);
        for (int i=0;i<r && i<n;++i) d[n-1-i] *= (float)i/(float)r;
        for (int i=0;i<a && i<n;++i) d[i] *= (float)i/(float)a; }
    return out;
}

double RoidedAudioProcessor::detectF0 (const Buffer& hit) const
{
    double sr=currentSampleRate; int n=hit.getNumSamples();
    int peakIdx=0; float peak=0;
    for (int i=0;i<n;++i){ float v=std::abs(hit.getSample(0,i));
        if (v>peak){peak=v;peakIdx=i;} }
    int segLen=(int)juce::jmin((double)n, sr*0.4);
    int s=juce::jlimit(0, juce::jmax(0,n-segLen), peakIdx-segLen/2);
    int lo=(int)(sr/180), hi=(int)(sr/30);
    double best=-1; int bestLag=lo;
    double e0=0; for (int i=0;i<segLen;++i){ double v=hit.getSample(0,s+i); e0+=v*v; }
    for (int lag=lo; lag<hi && lag<segLen; ++lag)
    { double ac=0; for (int i=0;i+lag<segLen;++i) ac+=hit.getSample(0,s+i)*hit.getSample(0,s+i+lag);
      ac/=(e0+1e-18); if (ac>best){best=ac;bestLag=lag;} }
    return juce::jlimit (30.0, 180.0, sr/(double)bestLag);
}

Buffer RoidedAudioProcessor::variationHit (const Buffer& hitSrc, int style, int varIdx,
                                           int hitVariant, double f0, juce::Random& rng) const
{
    double sr=currentSampleRate;
    const auto& S=kStyles[juce::jlimit(0,2,style)];
    float g=kGrad[varIdx];
    float wet=lerp(S.wet0,S.wet1,g), drive=lerp(S.drive0,S.drive1,g);
    float fold=lerp(S.fold0,S.fold1,g), fmr=lerp(S.fmr0,S.fmr1,g);
    float fmi=lerp(S.fmi0,S.fmi1,g), fg=lerp(S.fg0,S.fg1,g);
    float omix=lerp(S.omix0,S.omix1,g);
    float st0=lerp(S.pitch00,S.pitch01,g), st1=lerp(S.pitch10,S.pitch11,g);
    int osc=S.osc[varIdx]; int vowel=S.vowel[varIdx];
    float shift=S.shiftSeq[varIdx]; float stretch=S.stretchSeq[varIdx];
    // reroll jitter (seeded): small, gradient preserved
    shift += (rng.nextFloat()-0.5f)*30.0f*g;
    drive *= 1.0f+(rng.nextFloat()-0.5f)*0.15f*g;
    fmi   *= 1.0f+(rng.nextFloat()-0.5f)*0.3f*g;
    if (hitVariant>0)
    { vowel=kHitVowels[style][hitVariant]; osc=kHitOsc[style][hitVariant];
      const float fmiMul[4]={1,1.3f,0.75f,1.55f}, drvMul[4]={1,1.12f,0.92f,1.2f},
                  fgMul[4]={1,1.15f,0.9f,1.25f}, stAdd[4]={0,3,-2,5};
      fmi*=1+(fmiMul[hitVariant]-1)*g; drive*=1+(drvMul[hitVariant]-1)*g;
      fg*=1+(fgMul[hitVariant]-1)*g; st0+=stAdd[hitVariant]*g; }

    Buffer sub=lpCopy(hitSrc,sr,120);
    for (int i=0;i<sub.getNumSamples();++i){ float m=0.5f*(sub.getSample(0,i)+sub.getSample(1,i));
        sub.setSample(0,i,m); sub.setSample(1,i,m); }
    Buffer mid=hpCopy(hitSrc,sr,120);
    Buffer dry=mid;
    Buffer p=warpBuffer(mid,sr,st0,S.tau,st1,stretch);          // env pitch + warp
    for (int ch=0;ch<2;++ch){ auto* d=p.getWritePointer(ch);    // distortion
        for (int i=0;i<p.getNumSamples();++i){ double y=std::tanh(d[i]*drive);
            if (fold>0) y=(1-fold)*y+fold*std::sin(y*1.4); d[i]=(float)y; } }
    p=freqShift(p,sr,shift);                                    // SSB pitch character
    Buffer oscBuf=oscillatorLayer(hitSrc,sr,f0,osc,fmr,fmi,st0,S.tau,st1);
    double pr=rmsOf(p), orr=rmsOf(oscBuf)+1e-12;
    for (int ch=0;ch<2;++ch) for (int i=0;i<p.getNumSamples();++i)
        p.setSample(ch,i,(float)((1-omix)*p.getSample(ch,i)+omix*oscBuf.getSample(ch,i)*(pr/orr)));
    { Biquad f1,f2; f1.peak(sr,kVowels[vowel][0],1.2,fg); f1.processBuffer(p);
      f2.peak(sr,kVowels[vowel][1],1.4,fg*0.8); f2.processBuffer(p); } // formant
    p=lpCopy(p,sr,7500);                                        // anti-harsh
    Buffer mixed=p;
    for (int ch=0;ch<2;++ch) for (int i=0;i<p.getNumSamples();++i)
        mixed.setSample(ch,i,(1-wet)*dry.getSample(ch,i)+wet*p.getSample(ch,i));
    int tr=(int)(0.035*sr);                                     // transient preserved
    for (int ch=0;ch<2;++ch) for (int i=0;i<tr && i<mixed.getNumSamples();++i)
    { float ramp=0.25f+0.75f*(float)i/(float)tr;
      mixed.setSample(ch,i,mixed.getSample(ch,i)*ramp+dry.getSample(ch,i)*(1-ramp)); }
    Buffer y=mixed;
    for (int ch=0;ch<2;++ch) for (int i=0;i<y.getNumSamples();++i)
        y.setSample(ch,i,sub.getSample(ch,i)*S.subGain+mixed.getSample(ch,i)*1.12f);
    monoBelow(y,sr,150);
    y=ensureSub(y,sr,f0);
    { Biquad pres; pres.peak(sr,3500,0.9,g*2.0); pres.processBuffer(y); }
    return loudness(y,sr,kRmsTarget[style]);
}

Buffer RoidedAudioProcessor::flowLoop (const std::array<Buffer,4>& bank,
                                       int style, int varIdx, double f0) const
{
    double sr=currentSampleRate;
    double bpm=effectiveBpm();
    double scale=150.0/bpm;                       // patterns written @150
    double loopSec=3.2*scale;                     // 2 bars
    int n=(int)(loopSec*sr);
    Buffer y(2,n); y.clear();
    for (auto& ev : kPatterns[style][varIdx])
    { int s=(int)(ev.start*scale*sr);
      int len=(int)((ev.decay+0.15)*scale*sr);
      const Buffer& hit=bank[(size_t)ev.hit];
      len=juce::jmin(len,hit.getNumSamples());
      for (int i=0;i<len && s+i<n;++i)
      { double t=i/sr;
        double env=std::exp(-t/((ev.decay*scale)/1.7));
        int a=(int)(0.003*sr); if (i<a) env*= (double)i/a;
        for (int ch=0;ch<2;++ch)
            y.addSample(ch,s+i,(float)(hit.getSample(ch,i)*env*ev.gain)); } }
    y=ensureSub(y,sr,f0);
    return loudness(y,sr,kRmsTarget[style]);
}

void RoidedAudioProcessor::generate (bool reroll)
{
    const juce::ScopedLock sl (stateLock);
    if (! hasOriginal()) { statusText="Drop a bass first"; return; }
    pushUndo();
    if (reroll) ++seed;
    int style=juce::jlimit(0,2,(int)param("style"));
    bool loopMode=param("mode")>0.5f;
    Buffer hitSrc=segmentHit(1.6);
    double f0=detectF0(hitSrc);
    Buffer origHit=loudness(hitSrc,currentSampleRate,kRmsTarget[style]);
    for (int i=0;i<5;++i)
    { if (locks[(size_t)i] && hasSlot(i)) continue; // locked never regenerated (tab/mode/preset too)
      juce::Random rng(seed*7919+i*104729+style*1299709+(loopMode?31:7));
      Buffer vh=variationHit(hitSrc,style,i,0,f0,rng);
      float a=kAnchor[i];
      Buffer anchored=vh;
      for (int ch=0;ch<2;++ch) for (int s=0;s<vh.getNumSamples();++s)
          anchored.setSample(ch,s,(1-a)*origHit.getSample(ch,s)+a*vh.getSample(ch,s));
      anchored=loudness(ensureSub(anchored,currentSampleRate,f0),
                        currentSampleRate,kRmsTarget[style]);
      Buffer out;
      if (! loopMode) out=anchored;
      else
      { std::array<Buffer,4> bank;
        bank[0]=anchored;
        for (int h=1;h<4;++h)
        { juce::Random hrng((juce::int64) seed*15485863+i*32452843+h*49979687);
          Buffer sliced=sliceHit(hitSrc,currentSampleRate,kHitOff[h]*kGrad[i]);
          Buffer hv=variationHit(sliced,style,i,h,f0,hrng);
          Buffer anch=hv;
          for (int ch=0;ch<2;++ch) for (int s=0;s<hv.getNumSamples();++s)
              anch.setSample(ch,s,(1-a)*origHit.getSample(ch,s)+a*hv.getSample(ch,s));
          bank[(size_t)h]=loudness(ensureSub(anch,currentSampleRate,f0),
                                   currentSampleRate,kRmsTarget[style]); }
        out=flowLoop(bank,style,i,f0); }
      const juce::ScopedLock sl(stateLock);
      slots[(size_t)i]=out; }
    ++generationCounter;
    statusText=juce::String(loopMode?"2-bar loops":"One-shots")+" generated - Bass 1 safe, Bass 5 furthest";
    selectSlot(selected,false);
    refreshProcessed();
}

void RoidedAudioProcessor::selectSlot (int idx, bool preview)
{
    const juce::ScopedLock sl (stateLock);
    selected=juce::jlimit(0,4,idx);
    refreshProcessed();
    if (preview) previewSelected();
}

void RoidedAudioProcessor::startVoice (int note, float velocity, bool preview)
{
    // Audio thread only (audit P0-2): voices never touched from UI.
    Voice* v = &voices[0];
    for (auto& c : voices) { if (! c.active) { v = &c; break; } if (c.env < v->env) v = &c; }
    *v = Voice();
    v->active = true; v->preview = preview; v->note = note; v->velocity = velocity;
    v->rate = std::pow (2.0, (note - (int) param ("rootNote")) / 12.0);
}
void RoidedAudioProcessor::previewSelected() { previewPending = true; }
void RoidedAudioProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn()) startVoice (m.getNoteNumber(), m.getFloatVelocity(), false);
    else if (m.isNoteOff())
        for (auto& v : voices)
            if (v.active && ! v.preview && v.note == m.getNoteNumber()) { v.released = true; v.stage = 3; }
    else if (m.isAllNotesOff()) for (auto& v : voices) { v.released = true; v.stage = 3; }
    else if (m.isAllSoundOff()) for (auto& v : voices) v.active = false;
}

juce::StringArray RoidedAudioProcessor::presetNames()
{ return { "Gun Chop Heavy","Metal Grind","Pit Bounce",
           "Talking Growl","Scream Stack","Laser Lead",
           "Trench Hammer","Rubber Bounce","Dry Chop" }; }

void RoidedAudioProcessor::applyPreset (int idx)
{
    presetIndex=juce::jlimit(0,8,idx);
    int style=presetIndex/3;
    if (auto* p=apvts.getParameter("style")) p->setValueNotifyingHost((float)style/2.0f);
    seed=1000+presetIndex*137;
    statusText="Preset: "+presetNames()[presetIndex];
    if (hasOriginal()) generate(false);
}

void RoidedAudioProcessor::refreshProcessed()
{
    const juce::ScopedLock sl(stateLock);
    if (! hasSlot(selected)) { Buffer empty (2, 0);
        const juce::SpinLock::ScopedLockType pl (playLock); std::swap (processedSelected, empty); return; }
    Buffer y=slots[(size_t)selected];
    double sr=currentSampleRate;
    if (param("pitchOn")>0.5f) y=freqShift(y,sr,param("pitchHz"));
    if (param("cmbOn")>0.5f)
    { // user CMB comb: one knob = frequency, fixed musical feedback
      double freq=juce::jlimit(40.0,4000.0,(double)param("cmbFreq"));
      int delay=juce::jmax(1,(int)(sr/freq));
      Buffer in=y;
      for (int ch=0;ch<2;++ch){ auto* d=y.getWritePointer(ch); auto* x=in.getReadPointer(ch);
          for (int i=0;i<y.getNumSamples();++i)
          { float fb=(i>=delay)? d[i-delay]*0.55f : 0.0f; d[i]=x[i]*0.8f+fb; } }
      y=lpCopy(y,sr,9000); }
    if (param("subMonoOn")>0.5f) monoBelow(y,sr,150);
    if (param("stretchOn")>0.5f)
    { double ratio=juce::jlimit(0.25,2.0,param("stretch")/100.0);
      int outN=juce::jmax(1,(int)(y.getNumSamples()*ratio));
      Buffer rs(2,outN);
      for (int ch=0;ch<2;++ch) for (int i=0;i<outN;++i)
      { double src=i/ratio; int i0=(int)src; int i1=juce::jmin(y.getNumSamples()-1,i0+1);
        double fr=src-i0;
        rs.setSample(ch,i,(float)(y.getSample(ch,i0)*(1-fr)+y.getSample(ch,i1)*fr)); }
      y=rs; }
    // limiter ceiling -0.3 dB
    float peak=y.getMagnitude(0,y.getNumSamples());
    float ceil=std::pow(10.0f,-0.3f/20.0f);
    if (peak>ceil) y.applyGain(ceil/peak);
    { const juce::SpinLock::ScopedLockType pl (playLock); std::swap (processedSelected, y); }
}

juce::File RoidedAudioProcessor::renderDragOutFile()
{
    refreshProcessed();
    if (processedSelected.getNumSamples()==0) return {};
    Buffer y=processedSelected;
    // bake ADSR (attack shaves front, decay->sustain, release tail fade)
    double sr=currentSampleRate; int n=y.getNumSamples();
    double atk=param("attack")/1000.0, dec=param("decay")/1000.0,
           sus=param("sustain")/100.0, rel=param("release")/1000.0;
    for (int i=0;i<n;++i){ double t=i/sr; double env;
        if (t<atk) env=atk>0?t/atk:1.0;
        else if (t<atk+dec) env=1.0-(1.0-sus)*((t-atk)/juce::jmax(0.001,dec));
        else env=sus;
        double remain=(n-i)/sr; if (remain<rel) env*=remain/juce::jmax(0.001,rel);
        y.setSample(0,i,(float)(y.getSample(0,i)*env));
        y.setSample(1,i,(float)(y.getSample(1,i)*env)); }
    // normalize to -0.3 dB ceiling
    float peak=y.getMagnitude(0,n); float ceil=std::pow(10.0f,-0.3f/20.0f);
    if (peak>1e-6f) y.applyGain(ceil/peak);
    static const char* styleNames[3]={"Tearout","Dubstep","Riddim"};
    // Unique name in a durable folder: never overwrite an earlier drag-out,
    // so existing DAW clips can't change audio (audit P0-4).
    auto dir=juce::File::getSpecialLocation(juce::File::userMusicDirectory)
                 .getChildFile("Wheysted/ROIDED/Exports");
    if (dir.createDirectory().failed()) return {};
    auto file=dir.getNonexistentChildFile(
        "ROIDED_"+juce::String(styleNames[juce::jlimit(0,2,(int)param("style"))])
        +"_Bass"+juce::String(selected+1), ".wav", false);
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());
    if (stream==nullptr) return {};
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(stream.release(),sr,2,24,{},0));
    if (writer==nullptr) return {};
    if (! writer->writeFromAudioSampleBuffer(y,0,n))
    { writer.reset(); file.deleteFile(); return {}; }
    writer.reset();
    return file;
}

RoidedAudioProcessor::Snapshot RoidedAudioProcessor::takeSnapshot() const
{ Snapshot s; s.slots=slots; s.locks=locks; s.selected=selected;
  s.seed=seed; s.presetIndex=presetIndex; return s; }
void RoidedAudioProcessor::restoreSnapshot (const Snapshot& s)
{ const juce::ScopedLock sl(stateLock);
  slots=s.slots; locks=s.locks; selected=s.selected; seed=s.seed;
  presetIndex=s.presetIndex; ++generationCounter; refreshProcessed(); }
void RoidedAudioProcessor::pushUndo()
{ if (! hasSlot(0)) return;
  undoStack.push_back(takeSnapshot());
  if (undoStack.size()>20) undoStack.erase(undoStack.begin());
  redoStack.clear(); }
void RoidedAudioProcessor::undo()
{ const juce::ScopedLock sl (stateLock);
  if (undoStack.empty()) return;
  redoStack.push_back(takeSnapshot());
  auto s=undoStack.back(); undoStack.pop_back(); restoreSnapshot(s);
  statusText="Undo"; }
void RoidedAudioProcessor::redo()
{ const juce::ScopedLock sl (stateLock);
  if (redoStack.empty()) return;
  undoStack.push_back(takeSnapshot());
  auto s=redoStack.back(); redoStack.pop_back(); restoreSnapshot(s);
  statusText="Redo"; }

void RoidedAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const juce::ScopedLock sl (stateLock);
    auto state=apvts.copyState();
    juce::ValueTree extra("ROIDED_STATE");
    extra.setProperty("version",1,nullptr);
    extra.setProperty("selected",selected,nullptr);
    extra.setProperty("seed",seed,nullptr);
    extra.setProperty("presetIndex",presetIndex,nullptr);
    extra.setProperty("original",bufferToBase64(original),nullptr);
    for (int i=0;i<5;++i)
    { extra.setProperty("slot"+juce::String(i),bufferToBase64(slots[(size_t)i]),nullptr);
      extra.setProperty("lock"+juce::String(i),locks[(size_t)i],nullptr); }
    state.appendChild(extra,nullptr);
    if (auto xml=state.createXml()) copyXmlToBinary(*xml,destData);
}

void RoidedAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml=getXmlFromBinary(data,sizeInBytes))
    { auto tree=juce::ValueTree::fromXml(*xml);
      if (tree.hasType(apvts.state.getType()))
      { auto extra=tree.getChildWithName("ROIDED_STATE");
        if (extra.isValid()) tree.removeChild(extra,nullptr);
        apvts.replaceState(tree);
        if (extra.isValid())
        { const juce::ScopedLock sl(stateLock);
          selected=juce::jlimit(0,4,(int)extra.getProperty("selected",0));
          seed=(int)extra.getProperty("seed",1);
          presetIndex=juce::jlimit(0,8,(int)extra.getProperty("presetIndex",0));
          original=bufferFromBase64(extra.getProperty("original").toString());
          for (int i=0;i<5;++i)
          { slots[(size_t)i]=bufferFromBase64(
                extra.getProperty("slot"+juce::String(i)).toString());
            locks[(size_t)i]=(bool)extra.getProperty("lock"+juce::String(i),false); }
          ++generationCounter; refreshProcessed();
          statusText="Session recalled"; } } }
}

void RoidedAudioProcessor::renderVoices (juce::AudioBuffer<float>& buffer, int start, int num)
{
    // Caller holds playLock. Voices + processedSelected are audio-thread here.
    if (num <= 0) return;
    double sr=currentSampleRate;
    double atk=juce::jmax(0.001,param("attack")/1000.0);
    double dec=juce::jmax(0.001,param("decay")/1000.0);
    double sus=param("sustain")/100.0;
    double rel=juce::jmax(0.001,param("release")/1000.0);
    int outCh=buffer.getNumChannels();
    for (auto& v:voices)
    { if (!v.active) continue;
      if (processedSelected.getNumSamples() < 2) { v.active=false; continue; }
      for (int i=start;i<start+num;++i)
      { if (v.pos>=processedSelected.getNumSamples()-1)
        { if (v.preview || v.stage==3) { v.active=false; break; }
          v.pos=processedSelected.getNumSamples()-2; }
        double step=1.0/sr;
        if (v.stage==0){ v.env+=(float)(step/atk); if (v.env>=1){v.env=1;v.stage=1;} }
        else if (v.stage==1){ v.env-=(float)((1-sus)*step/dec);
                              if (v.env<=sus){v.env=(float)sus;v.stage=2;} }
        else if (v.stage==3){ v.env-=(float)(step/rel);
                              if (v.env<=0){v.env=0;v.active=false;break;} }
        int i0=(int)v.pos; double fr=v.pos-i0;
        for (int ch=0;ch<outCh;++ch)
        { int sch=juce::jmin(ch,processedSelected.getNumChannels()-1);
          float smp=(float)(processedSelected.getSample(sch,i0)*(1-fr)
                        + processedSelected.getSample(sch,i0+1)*fr);
          buffer.addSample(ch,i,smp*v.env*v.velocity); }
        v.pos+=v.rate; } }
}

void RoidedAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                         juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto* ph=getPlayHead())
        if (auto pos=ph->getPosition())
            if (pos->getBpm().hasValue()) hostBpm=*pos->getBpm();
    buffer.clear();
    const int n=buffer.getNumSamples();
    // Audio never takes stateLock (model lock); only try-locks the buffer swap.
    const juce::SpinLock::ScopedTryLockType lock (playLock);
    if (previewPending.exchange (false))
        startVoice ((int) param ("rootNote"), 0.9f, true);
    int done=0;
    for (const auto meta : midi) // sample-accurate; MIDI handled even if lock busy
    { const int at=juce::jlimit(done,n,meta.samplePosition);
      if (lock.isLocked()) renderVoices (buffer, done, at-done);
      done=at;
      handleMidi (meta.getMessage()); }
    if (lock.isLocked()) renderVoices (buffer, done, n-done);
    // Per-sample limiter ceiling -0.3 dB, instant attack / 80 ms release.
    const float ceil=std::pow(10.0f,-0.3f/20.0f);
    const float relCoef=1.0f-std::exp(-1.0f/(0.08f*(float)currentSampleRate));
    for (int i=0;i<n;++i)
    { float peak=0.0f;
      for (int ch=0;ch<buffer.getNumChannels();++ch)
          peak=juce::jmax(peak,std::abs(buffer.getSample(ch,i)));
      const float target=peak>ceil?ceil/peak:1.0f;
      limGain=target<limGain?target:limGain+(target-limGain)*relCoef;
      for (int ch=0;ch<buffer.getNumChannels();++ch)
          buffer.setSample(ch,i,buffer.getSample(ch,i)*limGain); }
}

juce::AudioProcessorEditor* RoidedAudioProcessor::createEditor()
{ return new RoidedAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{ return new RoidedAudioProcessor(); }
