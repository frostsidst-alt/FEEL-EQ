// SPDX-License-Identifier: AGPL-3.0-only
#include "PluginEditor.h"
namespace {
const auto black=juce::Colour(0xff101011), panel=juce::Colour(0xff19191b),
           gold=juce::Colour(0xffd5ae6a), ivory=juce::Colour(0xfff8f4eb),
           muted=juce::Colour(0xffa19b90), line=juce::Colour(0xff34312b);
const std::array<const char*,6> descriptors {"18 Hz • shelf","65 Hz • shelf","280 Hz • bell",
    "2.8 kHz • bell","12 kHz • shelf","40 kHz • analog-inspired"};
const std::array<const char*,6> tips {
    "Deep: feel the foundation. Add only if the track has room; reduce rumble or excessive sub energy.",
    "Sub: turn toward the weight you want from the bass and kick. Cut if the low end becomes crowded.",
    "Body: add intimacy and warmth, or turn left to reveal space when the low mids sound congested.",
    "Presence: bring the sound closer and reveal articulation. Pull back if the sound becomes sharp or forward.",
    "Air: open up dull or covered sounds. Keep the gain low if consonants or cymbals get brittle.",
    "Air Riser: a tiny lift across the upper audible range at normal sample rates, inspired by a 40 kHz shelf. No new harmonics."
};
struct Preset { const char* name; std::array<float,6> values; float trim; };
const std::array<Preset,8> sounds {{
    {"Flat",{},0},
    {"Intimate vocal",{0,-.8f,1.3f,.6f,.2f,0},-.4f},
    {"Clear, not bright",{0,-.5f,-1.7f,.5f,.2f,0},0},
    {"Soft focus",{0,0,.7f,-1.3f,-.5f,0},0},
    {"Open air",{0,0,-.6f,.3f,1.4f,3.0f},-.4f},
    {"Deep foundation",{2.0f,1.1f,-.6f,0,0,0},-.5f},
    {"Tight low end",{-2,-1.2f,-1.2f,0,0,0},0},
    {"Subtle polish",{0,.4f,-.5f,.4f,.7f,1.5f},-.3f}
}};
juce::Font font(float size,bool bold=false) {
    return juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));
}
}
FeelLook::FeelLook() {
    setColour(juce::Slider::textBoxTextColourId,ivory);
    setColour(juce::Slider::textBoxBackgroundColourId,black);
    setColour(juce::Slider::textBoxOutlineColourId,line);
    setColour(juce::Slider::textBoxHighlightColourId,gold.withAlpha(.25f));
    setColour(juce::Slider::trackColourId,gold);
    setColour(juce::Slider::thumbColourId,gold);
    setColour(juce::ComboBox::backgroundColourId,black);
    setColour(juce::ComboBox::textColourId,ivory);
    setColour(juce::ComboBox::outlineColourId,line);
    setColour(juce::ComboBox::arrowColourId,gold);
    setColour(juce::PopupMenu::backgroundColourId,panel);
    setColour(juce::PopupMenu::textColourId,ivory);
    setColour(juce::PopupMenu::highlightedBackgroundColourId,gold);
    setColour(juce::PopupMenu::highlightedTextColourId,black);
    setColour(juce::TextButton::buttonColourId,panel);
    setColour(juce::TextButton::buttonOnColourId,gold);
    setColour(juce::TextButton::textColourOffId,ivory);
    setColour(juce::TextButton::textColourOnId,black);
}
void FeelLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&) {
    const float r=juce::jmin((float)w,(float)h)*.36f;
    const float cx=x+w*.5f, cy=y+h*.5f;
    const float a=start+pos*(end-start), middle=(start+end)*.5f;
    auto arc=[&](float lo,float hi,float radius,juce::Colour c,float thickness) {
        juce::Path p; p.addCentredArc(cx,cy,radius,radius,0,lo,hi,true);
        g.setColour(c); g.strokePath(p,juce::PathStrokeType(thickness,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    };
    arc(start,end,r+10,line,3.f);
    if(std::abs(a-middle)>.003f) arc(juce::jmin(a,middle),juce::jmax(a,middle),r+10,gold,3.f);
    for(int i=0;i<=12;++i) {
        const float ang=start+(end-start)*i/12.f;
        g.setColour(i==6?ivory:muted.withAlpha(.45f));
        const float r1=r+15.f, r2=r+19.f+(i==6?3.f:0.f);
        g.drawLine(cx+std::sin(ang)*r1,cy-std::cos(ang)*r1,cx+std::sin(ang)*r2,cy-std::cos(ang)*r2,i==6?1.8f:1.f);
    }
    const juce::Rectangle<float> face(cx-r,cy-r,2*r,2*r);
    g.setColour(juce::Colours::black.withAlpha(.6f)); g.fillEllipse(face.translated(0,4).expanded(1));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff49443c),cx,cy-r,juce::Colour(0xff141415),cx,cy+r,false));
    g.fillEllipse(face);
    g.setColour(gold.withAlpha(.65f));g.drawEllipse(face,1.2f);
    auto face2=face.reduced(5);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff313033),cx-r,cy-r,juce::Colour(0xff1a191a),cx+r,cy+r,false));
    g.fillEllipse(face2);
    g.setColour(juce::Colour(0xff44403b));g.drawEllipse(face2,1.0f);
    g.setColour(gold);
    g.drawLine(cx+std::sin(a)*(r*.42f),cy-std::cos(a)*(r*.42f),
               cx+std::sin(a)*(r*.82f),cy-std::cos(a)*(r*.82f),3.7f);
}
FeelEditor::FeelEditor(FeelProcessor& p):AudioProcessorEditor(&p),processor(p) {
    setLookAndFeel(&style); setOpaque(true);
    for(int i=0;i<feel::bands;++i) {
        auto& k=knobs[i];
        k.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        k.setRotaryParameters(juce::MathConstants<float>::pi*1.25f,juce::MathConstants<float>::pi*2.75f,true);
        k.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,25);
        k.setTextValueSuffix(" dB"); k.setNumDecimalPlacesToDisplay(1);
        k.setDoubleClickReturnValue(true,0.f); k.setMouseDragSensitivity(200);
        k.setTooltip(tips[i]); k.setName(FeelProcessor::names[i]);
        k.onDragStart=[this,i]{selectBand(i);};
        k.onValueChange=[this]{ if(!settingPreset) presets.setSelectedId(0,juce::dontSendNotification); repaint(); };
        addAndMakeVisible(k);
        attachments[i]=std::make_unique<FeelProcessor::APVTS::SliderAttachment>(p.parameters,FeelProcessor::ids[i],k);
        labels[i].setButtonText(juce::String(FeelProcessor::names[i]).toUpperCase());
        labels[i].setTooltip(tips[i]); labels[i].onClick=[this,i]{selectBand(i);};
        addAndMakeVisible(labels[i]);
    }
    presets.setTextWhenNothingSelected("Custom");
    for(size_t i=0;i<sounds.size();++i) presets.addItem(sounds[i].name,(int)i+1);
    presets.onChange=[this]{if(presets.getSelectedId()>0)loadPreset(presets.getSelectedId()-1);};
    addAndMakeVisible(presets);
    dry.setClickingTogglesState(true); addAndMakeVisible(dry);
    dryAttachment=std::make_unique<FeelProcessor::APVTS::ButtonAttachment>(p.parameters,"compare",dry);
    showGraph.setClickingTogglesState(true);showGraph.setToggleState(true,juce::dontSendNotification);
    showGraph.onClick=[this]{graphVisible=showGraph.getToggleState();repaint();};addAndMakeVisible(showGraph);
    resetButton.onClick=[this]{loadPreset(0);};addAndMakeVisible(resetButton);
    output.setSliderStyle(juce::Slider::LinearHorizontal);
    output.setTextBoxStyle(juce::Slider::TextBoxRight,false,72,26);
    output.setTextValueSuffix(" dB"); output.setNumDecimalPlacesToDisplay(1);
    output.setDoubleClickReturnValue(true,0.f);output.setName("Output trim");
    addAndMakeVisible(output);
    outputAttachment=std::make_unique<FeelProcessor::APVTS::SliderAttachment>(p.parameters,"trim",output);
    auto current=p.gains(); bool flat=true; for(auto v:current)flat=flat&&std::abs(v)<.05f;
    if(flat&&std::abs(p.trim())<.05f) presets.setSelectedId(1,juce::dontSendNotification);
    selectBand(2); setResizable(true,true);setResizeLimits(820,482,1240,740);setSize(960,530);
    startTimerHz(20);
}
FeelEditor::~FeelEditor(){ stopTimer(); setLookAndFeel(nullptr); }
void FeelEditor::timerCallback(){repaint();}
void FeelEditor::selectBand(int i){
    selected=i;for(int j=0;j<feel::bands;++j)labels[j].setToggleState(i==j,juce::dontSendNotification);repaint();
}
void FeelEditor::loadPreset(int i) {
    if(i<0||i>=(int)sounds.size())return;
    settingPreset=true;
    for(int b=0;b<feel::bands;++b)processor.setParameter(FeelProcessor::ids[b],sounds[i].values[b]);
    processor.setParameter("trim",sounds[i].trim);
    presets.setSelectedId(i+1,juce::dontSendNotification);
    settingPreset=false;repaint();
}
void FeelEditor::resized(){
    const int w=getWidth(); const int h=getHeight();
    presets.setBounds(w-458,24,164,32);resetButton.setBounds(w-286,24,72,32);
    dry.setBounds(w-206,24,96,32);showGraph.setBounds(w-102,24,78,32);
    const int left=24, spacing=(w-48)/6, knobTop=97, knobH=juce::jmin(180,h/3);
    for(int i=0;i<feel::bands;++i){
        const int x=left+i*spacing;
        labels[i].setBounds(x+8,78,spacing-16,28);
        knobs[i].setBounds(x+4,knobTop+26,spacing-8,knobH-18);
    }
    output.setBounds(w-260,h-43,236,30);
}
void FeelEditor::paint(juce::Graphics& g){
    const int w=getWidth(), h=getHeight();
    g.fillAll(black);
    g.setColour(gold);g.fillRect(0,0,w,3);
    g.setColour(ivory);g.setFont(font(32,true));g.drawText("F E E L",24,12,200,45,juce::Justification::centredLeft);
    g.setFont(font(12));g.setColour(muted);g.drawText("MUSICAL EQUALIZER",25,49,220,16,juce::Justification::centredLeft);
    g.setColour(line);g.fillRect(24,70,w-48,1);
    const int step=(w-48)/6, knobH=juce::jmin(180,h/3), descY=107, knobBottom=123+knobH-18;
    for(int i=0;i<feel::bands;++i){
        const int x=24+i*step;
        g.setColour(i==selected?gold:muted);g.setFont(font(11));
        g.drawText(descriptors[i],x,descY,step,16,juce::Justification::centred,true);
        if(i>0){g.setColour(line.withAlpha(.65f));g.fillRect(x,88,1,knobBottom-88);}
    }
    const int cardY=knobBottom+9, cardBottom=h-100;
    auto graph=juce::Rectangle<float>(24.f,(float)cardY,(float)(w-48),juce::jmax(60.f,(float)(cardBottom-cardY)));
    g.setColour(panel);g.fillRoundedRectangle(graph,8);
    if(graphVisible)drawCurve(g,graph.reduced(14,9));
    else {
        g.setColour(gold);g.setFont(font(18,true));g.drawText("Trust your ears.",graph.toNearestInt().reduced(18),juce::Justification::centred);
    }
    g.setColour(gold);g.setFont(font(12,true));g.drawText("LISTENING GUIDE  /  "+juce::String(FeelProcessor::names[selected]).toUpperCase(),
        24,h-92,w-48,17,juce::Justification::centredLeft);
    g.setColour(ivory);g.setFont(font(13));g.drawFittedText(tips[selected],24,h-74,w-48,30,juce::Justification::centredLeft,2);
    g.setColour(line);g.fillRect(24,h-44,w-48,1);
    g.setColour(muted);g.setFont(font(12));g.drawText("DRAG  •  DOUBLE-CLICK TO RESET",24,h-40,w-350,28,juce::Justification::centredLeft);
    g.setColour(ivory);g.drawText("OUTPUT",w-326,h-43,65,30,juce::Justification::centredRight);
}
void FeelEditor::drawCurve(juce::Graphics& g,juce::Rectangle<float> r){
    const double sr=processor.displayRate(), lo=15, hi=juce::jmin(40000.,sr*.499);
    auto xx=[&](double f){return r.getX()+r.getWidth()*(float)(std::log(f/lo)/std::log(hi/lo));};
    auto yy=[&](double db){return r.getCentreY()-r.getHeight()*.40f*(float)(db/12.);};
    auto values=processor.gains(); if(processor.compare())values.fill(0.f);
    g.setFont(font(10));
    for(auto f:{20.,50.,100.,200.,500.,1000.,2000.,5000.,10000.,20000.,40000.}){
        if(f>=hi)continue;
        float x=xx(f);g.setColour(line);g.drawVerticalLine((int)x,r.getY(),r.getBottom()-12);
        g.setColour(muted);auto txt=f>=1000?juce::String(f/1000.,0)+"k":juce::String(f,0);
        g.drawText(txt,(int)x-15,(int)r.getBottom()-12,30,12,juce::Justification::centred);
    }
    for(int db:{-12,-6,0,6,12}) {
        g.setColour(db==0?muted.withAlpha(.6f):line.withAlpha(.7f));
        g.drawHorizontalLine((int)yy(db),r.getX(),r.getRight());
    }
    std::array<feel::Coeff,feel::bands> coefficients;
    for(int b=0;b<feel::bands;++b) coefficients[b]=feel::design(b,sr,values[b]);
    juce::Path response;
    const int n=juce::jmax(2,(int)r.getWidth());
    for(int i=0;i<=n;++i){
        double f=lo*std::pow(hi/lo,(double)i/n);
        double dB=0.;for(const auto& c:coefficients)dB+=feel::response(c,sr,f);
        float y=juce::jlimit(r.getY()+2,r.getBottom()-15,yy(dB));
        if(i==0)response.startNewSubPath(xx(f),y);else response.lineTo(xx(f),y);
    }
    juce::Path fill=response;fill.lineTo(r.getRight(),yy(0));fill.lineTo(r.getX(),yy(0));fill.closeSubPath();
    g.setColour(gold.withAlpha(.12f));g.fillPath(fill);g.setColour(gold);g.strokePath(response,juce::PathStrokeType(2.f));
    g.setColour(ivory);g.drawText(processor.compare()?"DRY":"EQ RESPONSE · "+juce::String(sr/1000.,1)+" kHz",
        (int)r.getX()+5,(int)r.getY(),juce::jmin(240,(int)r.getWidth()),13,juce::Justification::centredLeft);
}
