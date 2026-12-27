// DelayTests — offline DSP/GUI tests for Faflov Delay.
//   ./DelayTests                    DSP + state + preset checks
//   ./DelayTests --gui-smoke        editor creation/paint/drag checks
//   ./DelayTests --screenshots <dir>  PNG evidence (deleteFile first)
// Exit code 0 = all checks passed.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#if JUCE_LINUX || JUCE_WINDOWS
namespace juce::detail { bool dispatchNextMessageOnSystemQueue (bool); }
#endif
#include <cstdio>
#include <cmath>
#include <functional>
#include <random>
#include <vector>

static int failures = 0;
static int checks = 0;
#define CHECK(cond, msg) do { \
    ++checks; \
    if (!(cond)) { ++failures; std::printf ("FAIL: %s\n", msg); } \
    else { std::printf ("ok: %s\n", msg); } \
} while (0)


// Header window-size pill (shared/FaflovWindowSize.h) finder.
static faflov::WindowSizeBar* findSizeBar (juce::Component* c)
{
    for (auto* child : c->getChildren())
    {
        if (auto* bar = dynamic_cast<faflov::WindowSizeBar*> (child))
            return bar;
        if (auto* found = findSizeBar (child))
            return found;
    }
    return nullptr;
}

static void setParam (FaflovDelayAudioProcessor& p, const char* id, float v)
{
    if (auto* param = p.apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (v));
}
static float getParam (FaflovDelayAudioProcessor& p, const char* id)
{
    if (auto* param = p.apvts.getParameter (id))
        return param->convertFrom0to1 (param->getValue());
    return 0.0f;
}

// Neutral: 100 ms, no sync/feedback colour, full wet, no duck.
static void neutral (FaflovDelayAudioProcessor& p)
{
    setParam (p, "timeMs", 100.0f);
    setParam (p, "sync", 0.0f);
    setParam (p, "feedback", 0.0f);
    setParam (p, "lpHz", 18000.0f);
    setParam (p, "hpHz", 20.0f);
    setParam (p, "pingPong", 0.0f);
    setParam (p, "mix", 100.0f);
    setParam (p, "duck", 0.0f);
    setParam (p, "wow", 0.0f);
    setParam (p, "drive", 0.0f);
    setParam (p, "outputGain", 0.0f);
    setParam (p, "bypass", 0.0f);
    setParam (p, "motion", 1.0f);
}

struct Capture { std::vector<float> l, r; bool finite = true; float peak = 0.0f; };

// Impulse at sample 0 on the chosen channels, then silence.
static Capture runImpulse (FaflovDelayAudioProcessor& p, double seconds,
                           float ampL, float ampR, double sr = 48000.0,
                           int blockSize = 512)
{
    Capture c;
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    const int total = (int) (seconds * sr);
    for (int done = 0; done < total; done += blockSize)
    {
        const int n = juce::jmin (blockSize, total - done);
        buffer.setSize (2, n, false, false, true);
        buffer.clear();
        if (done == 0)
        {
            buffer.setSample (0, 0, ampL);
            buffer.setSample (1, 0, ampR);
        }
        p.processBlock (buffer, midi);
        for (int i = 0; i < n; ++i)
        {
            const float l = buffer.getSample (0, i);
            const float r = buffer.getSample (1, i);
            if (! std::isfinite (l) || ! std::isfinite (r)) c.finite = false;
            c.peak = juce::jmax (c.peak, std::abs (l), std::abs (r));
            c.l.push_back (l);
            c.r.push_back (r);
        }
    }
    return c;
}

static Capture runSignal (FaflovDelayAudioProcessor& p, double seconds,
                          const std::function<float (int)>& genL,
                          const std::function<float (int)>& genR,
                          double sr = 48000.0, int blockSize = 512)
{
    Capture c;
    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    const int total = (int) (seconds * sr);
    for (int done = 0; done < total; done += blockSize)
    {
        const int n = juce::jmin (blockSize, total - done);
        buffer.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            buffer.setSample (0, i, genL (done + i));
            buffer.setSample (1, i, genR (done + i));
        }
        p.processBlock (buffer, midi);
        for (int i = 0; i < n; ++i)
        {
            const float l = buffer.getSample (0, i);
            const float r = buffer.getSample (1, i);
            if (! std::isfinite (l) || ! std::isfinite (r)) c.finite = false;
            c.peak = juce::jmax (c.peak, std::abs (l), std::abs (r));
            c.l.push_back (l);
            c.r.push_back (r);
        }
    }
    return c;
}

static float peakIn (const std::vector<float>& x, int from, int to)
{
    float pk = 0.0f;
    for (int i = juce::jmax (0, from); i < juce::jmin (to, (int) x.size()); ++i)
        pk = juce::jmax (pk, std::abs (x[(size_t) i]));
    return pk;
}
static int argPeakIn (const std::vector<float>& x, int from, int to)
{
    int best = from;
    float pk = -1.0f;
    for (int i = juce::jmax (0, from); i < juce::jmin (to, (int) x.size()); ++i)
        if (std::abs (x[(size_t) i]) > pk) { pk = std::abs (x[(size_t) i]); best = i; }
    return best;
}
static double rmsIn (const std::vector<float>& x, int from, int to)
{
    double s = 0.0;
    int n = 0;
    for (int i = juce::jmax (0, from); i < juce::jmin (to, (int) x.size()); ++i)
    { s += (double) x[(size_t) i] * x[(size_t) i]; ++n; }
    return n > 0 ? std::sqrt (s / n) : 0.0;
}

#if JUCE_LINUX
#include <dlfcn.h>
static void internWmAtomsForXvfb()
{
    void* lib = dlopen ("libX11.so.6", RTLD_NOW);
    if (lib == nullptr) return;
    using OpenDisplay = void* (*) (const char*);
    using InternAtom = unsigned long (*) (void*, const char*, int);
    using CloseDisplay = int (*) (void*);
    auto openDisplay = (OpenDisplay) dlsym (lib, "XOpenDisplay");
    auto internAtom = (InternAtom) dlsym (lib, "XInternAtom");
    auto closeDisplay = (CloseDisplay) dlsym (lib, "XCloseDisplay");
    if (openDisplay && internAtom && closeDisplay)
    {
        if (void* display = openDisplay (nullptr))
        {
            static const char* names[] = {
                "WM_PROTOCOLS", "WM_TAKE_FOCUS", "WM_DELETE_WINDOW",
                "_NET_WM_PING", "WM_CHANGE_STATE", "WM_STATE",
                "_NET_WM_WINDOW_TYPE", "_NET_WM_STATE",
                "_NET_WM_STATE_HIDDEN", "_NET_WM_WINDOW_TYPE_NORMAL",
                "_NET_WM_WINDOW_TYPE_COMBO", "_NET_WM_ALLOWED_ACTIONS",
                "_NET_WM_ACTION_RESIZE", "_NET_WM_ACTION_FULLSCREEN",
                "_NET_WM_ACTION_MINIMIZE", "_NET_WM_ACTION_CLOSE",
                "_NET_WM_STATE_SKIP_TASKBAR", "_NET_WM_STATE_ABOVE",
                "_NET_WM_STATE_FULLSCREEN", "_MOTIF_WM_HINTS",
            };
            for (const char* name : names)
                internAtom (display, name, 0);
            closeDisplay (display);
        }
    }
    using SetErrorHandler = void* (*) (void*);
    if (auto setErrorHandler = (SetErrorHandler) dlsym (lib, "XSetErrorHandler"))
        setErrorHandler ((void*) +[] (void*, void*) { return 0; });
}
#else
static void internWmAtomsForXvfb() {}
#endif

static bool writePng (const juce::Image& img, const juce::File& png)
{
    png.deleteFile();
    juce::FileOutputStream out (png);
    if (! out.openedOk()) return false;
    juce::PNGImageFormat fmt;
    return fmt.writeImageToStream (img, out);
}

// ---- preset audit (2026-12-14): 20 ms 1 kHz burst 0.5 LEFT only
// (so rTailDb proves ping-pong presets really alternate),
// then 6 s silence. Reports effective time (120 BPM host default),
// first-repeat level and tail energy vs the dry burst, L/R tail
// balance (ping-pong check) and how long repeats stay above
// -45 dBFS. Ducking acts while the burst sounds; repeats after it
// are what the listener hears as the preset's strength.
static int runAuditPresets()
{
    juce::ScopedJuceInitialiser_GUI gui;
    std::printf ("name,sync,effMs,fb,mix,duck,firstRepeatDb,tailRmsDb,peakAfterDb,rTailDb,above45ms\n");
    const auto& presets = FaflovDelayAudioProcessor::getFactoryPresets();
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        p.applyFactoryPreset (i);
        const int burst = 960; // 20 ms
        auto c = runSignal (p, 6.0,
            [burst] (int n) { return n < burst
                ? 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 1000.0 * n / 48000.0)
                          * (float) std::sin (juce::MathConstants<double>::pi * n / burst)
                : 0.0f; },
            [] (int) { return 0.0f; });
        const double effMs = p.effectiveTimeMs.load();
        const int dryEnd = burst + 2400; // burst + 50 ms guard
        const double dryRms = rmsIn (c.l, 0, burst);
        const int repStart = (int) (effMs * 48.0);
        const double firstRms = rmsIn (c.l, repStart, repStart + burst + 2400);
        double tailSq = 0.0; int tailN = 0, lastAbove = 0;
        float peakAfter = 0.0f;
        for (int n = dryEnd; n < (int) c.l.size(); ++n)
        {
            tailSq += (double) c.l[(size_t) n] * c.l[(size_t) n]
                    + (double) c.r[(size_t) n] * c.r[(size_t) n];
            ++tailN;
            peakAfter = juce::jmax (peakAfter, std::abs (c.l[(size_t) n]),
                                    std::abs (c.r[(size_t) n]));
            if (std::abs (c.l[(size_t) n]) > 0.0056f
                || std::abs (c.r[(size_t) n]) > 0.0056f)
                lastAbove = n;
        }
        const double tailRms = std::sqrt (tailSq / juce::jmax (1, tailN));
        const double rRms = rmsIn (c.r, dryEnd, (int) c.r.size());
        const auto& pr = presets[(size_t) i];
        auto db = [] (double x) { return 20.0 * std::log10 (std::max (1.0e-9, x)); };
        std::printf ("%s,%.0f,%.0f,%.0f,%.0f,%.0f,%.1f,%.1f,%.1f,%.1f,%.0f\n",
                     pr.name, pr.sync, effMs, pr.feedback, pr.mix, pr.duck,
                     db (firstRms / dryRms), db (tailRms / dryRms),
                     db (peakAfter / 0.5), db (rRms / dryRms),
                     lastAbove / 48.0);
    }
    return 0;
}

int main (int argc, char* argv[])
{
    const juce::String mode = argc >= 2 ? juce::String (argv[1]) : juce::String();
    if (mode == "--audit-presets") return runAuditPresets();

    if (mode == "--screenshots" && argc >= 3)
    {
        internWmAtomsForXvfb();
        juce::ScopedJuceInitialiser_GUI gui;
        juce::File dir (argv[2]);
        dir.createDirectory();
        // Let the smooth-open overlay fade out (200 ms + hold)
        // before painting, or shots are blank cream frames.
        auto pumpSmoothOpen = []
        {
            const auto deadline = juce::Time::getMillisecondCounter() + 400;
            while (juce::Time::getMillisecondCounter() < deadline)
            {
                juce::Timer::callPendingTimersSynchronously();
               #if JUCE_LINUX || JUCE_WINDOWS
                while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {}
               #endif
                juce::Thread::sleep (2);
            }
        };
        auto shot = [&] (const char* name,
                         std::function<void (FaflovDelayAudioProcessor&)> setup)
        {
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            setup (p);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            pumpSmoothOpen();
            if (auto* delayEd = dynamic_cast<FaflovDelayEditor*> (ed.get()))
                delayEd->refreshForTest();
            juce::Image img (juce::Image::RGB, ed->getWidth(), ed->getHeight(), true);
            juce::Graphics g (img);
            ed->paintEntireComponent (g, false);
            juce::File png = dir.getChildFile (juce::String (name) + ".png");
            const bool ok = writePng (img, png);
            std::printf ("wrote screenshot: %s (%dx%d) %s\n",
                         png.getFullPathName().toRawUTF8(),
                         img.getWidth(), img.getHeight(), ok ? "" : "FAILED");
            CHECK (ok && png.existsAsFile() && png.getSize() > 10000,
                   "screenshot file written with content");
        };
        shot ("delay-default", [] (FaflovDelayAudioProcessor& p)
        {
            runSignal (p, 0.5, [] (int i) { return 0.5f * std::sin (i * 0.05f); },
                       [] (int i) { return 0.5f * std::sin (i * 0.05f); });
        });
        // Hover-note evidence pair (group D, 2026-12-16).
        shot ("d-delay-default", [] (FaflovDelayAudioProcessor& p)
        {
            runSignal (p, 0.5, [] (int i) { return 0.5f * std::sin (i * 0.05f); },
                       [] (int i) { return 0.5f * std::sin (i * 0.05f); });
        });
        {
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            pumpSmoothOpen();
            if (auto* delayEd = dynamic_cast<FaflovDelayEditor*> (ed.get()))
            {
                delayEd->refreshForTest();
                delayEd->showHoverNoteForTest (0);
            }
            juce::Image img (juce::Image::RGB, ed->getWidth(), ed->getHeight(), true);
            juce::Graphics g (img);
            ed->paintEntireComponent (g, false);
            juce::File png = dir.getChildFile ("d-delay-hover.png");
            const bool ok = writePng (img, png);
            std::printf ("wrote screenshot: %s (%dx%d) %s\n",
                         png.getFullPathName().toRawUTF8(),
                         img.getWidth(), img.getHeight(), ok ? "" : "FAILED");
            CHECK (ok && png.existsAsFile() && png.getSize() > 10000,
                   "d-delay-hover screenshot written");
        }
        shot ("delay-pingpong-sync", [] (FaflovDelayAudioProcessor& p)
        {
            p.applyFactoryPreset (3); // Guitar Ping-Pong Sixteenths
            runSignal (p, 0.8, [] (int i) { return 0.6f * std::sin (i * 0.03f); },
                       [] (int i) { return 0.6f * std::sin (i * 0.03f); });
        });
        shot ("delay-worship-dotted", [] (FaflovDelayAudioProcessor& p)
        {
            p.applyFactoryPreset (2); // Guitar Dotted Eighth
            runSignal (p, 0.8, [] (int i) { return 0.6f * std::sin (i * 0.04f); },
                       [] (int i) { return 0.6f * std::sin (i * 0.04f); });
        });
        {
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            pumpSmoothOpen();
            faflovPsalm::snapshotPsalmStates (*ed, dir, "delay");
            CHECK (dir.getChildFile ("delay-scroll.png").existsAsFile(),
                   "psalm scroll screenshot written");
            CHECK (dir.getChildFile ("delay-scroll-expanded.png").existsAsFile(),
                   "psalm expanded screenshot written");
        }
        {
            // Header size pill evidence: panel open at the
            // forced/default percent, then 70% and 50% (panel
            // open at 50% shows the fixed-size way back up).
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            pumpSmoothOpen();
            auto* bar = findSizeBar (ed.get());
            CHECK (bar != nullptr, "size screenshot: pill present");
            auto sizeShot = [&] (const char* name)
            {
                pumpSmoothOpen();
                juce::Image img (juce::Image::RGB, ed->getWidth(),
                                 ed->getHeight(), true);
                juce::Graphics g (img);
                ed->paintEntireComponent (g, false);
                juce::File png = dir.getChildFile (juce::String (name) + ".png");
                const bool ok = writePng (img, png);
                std::printf ("wrote screenshot: %s (%dx%d) %s\n",
                             png.getFullPathName().toRawUTF8(),
                             img.getWidth(), img.getHeight(),
                             ok ? "" : "FAILED");
                CHECK (ok && png.existsAsFile(), "size screenshot written");
            };
            if (bar != nullptr)
            {
                bar->selectPercent (100);
                sizeShot ("delay-size-100");
                bar->selectPercent (75);
                sizeShot ("delay-size-75");
                bar->selectPercent (100);
            }
        }
        std::printf ("\n%d checks, %d failures\n", checks, failures);
        return failures == 0 ? 0 : 1;
    }

    if (mode == "--gui-smoke")
    {
        internWmAtomsForXvfb();
        juce::ScopedJuceInitialiser_GUI gui;
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        CHECK (ed != nullptr, "gui: editor created");
        CHECK (ed->getWidth() == 880 && ed->getHeight() == 540,
               "gui: default size 880x540 (shrink layout)");
        // Hover note (2026-12-16): one caption-strip zone, and
        // it must not cover the orbit (satellite drag).
        if (auto* delayEd = dynamic_cast<FaflovDelayEditor*> (ed.get()))
        {
            CHECK (delayEd->hoverZoneCountForTest() == 1,
                   "gui: 1 hover-note zone");
            CHECK (! delayEd->hoverZoneAreaForTest (0)
                         .intersects (delayEd->orbitBoundsForTest()),
                   "gui: hover zone clear of draggable orbit");
            delayEd->showHoverNoteForTest (0);
            CHECK (delayEd->hoverTextForTest()
                       .contains ("Orbit radius = echo time"),
                   "gui: caption hover carries orbit explanation");
            delayEd->showHoverNoteForTest (-1);
        }
        // Let the smooth-open fade finish before sampling colours
        // (painting during the fade reads as a blank cream editor).
        {
            const auto deadline = juce::Time::getMillisecondCounter() + 500;
            while (juce::Time::getMillisecondCounter() < deadline)
            {
                juce::Timer::callPendingTimersSynchronously();
               #if JUCE_LINUX || JUCE_WINDOWS
                while (juce::detail::dispatchNextMessageOnSystemQueue (true)) {}
               #endif
                juce::Thread::sleep (2);
            }
        }
        juce::Image img (juce::Image::RGB, ed->getWidth(), ed->getHeight(), true);
        juce::Graphics g (img);
        ed->paintEntireComponent (g, false);
        std::vector<juce::uint32> colours;
        for (int y = 8; y < img.getHeight(); y += 16)
            for (int x = 8; x < img.getWidth(); x += 16)
            {
                const auto c = img.getPixelAt (x, y).getARGB();
                if (std::find (colours.begin(), colours.end(), c) == colours.end())
                    colours.push_back (c);
            }
        std::printf ("gui: distinct sampled colours = %d\n", (int) colours.size());
        CHECK (colours.size() > 12, "gui: painted editor is not blank");
        for (auto [w, h] : { std::pair { 700, 430 }, std::pair { 1100, 675 } })
        {
            ed->setSize (w, h);
            juce::Image img2 (juce::Image::RGB, w, h, true);
            juce::Graphics g2 (img2);
            ed->paintEntireComponent (g2, false);
            CHECK (img2.getPixelAt (w / 2, h / 2).getARGB() != 0,
                   "gui: resized editor paints");
        }
        ed->setSize (880, 540);
        auto* delayEd = dynamic_cast<FaflovDelayEditor*> (ed.get());
        CHECK (delayEd != nullptr, "gui: editor type");
        if (delayEd != nullptr)
        {
            // Header window-size buttons (2026-12-16): exactly
            // two direct buttons, 75% / 100%, right of the name.
            // Whole button clickable, proportional resize,
            // legacy percents migrate to 75.
            {
                using Bar = faflov::WindowSizeBar;
                CHECK (Bar::numSteps == 2
                       && Bar::percents[0] == 75
                       && Bar::percents[1] == 100,
                       "size: ladder is exactly 75/100");
                CHECK (Bar::parseStoredIndex ("75") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("100") == Bar::indexForPercent (100),
                       "size: stored percent parses");
                CHECK (Bar::parseStoredIndex ("25") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("50") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("70") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("85") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("S") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("0") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("0.8") == Bar::indexForPercent (75)
                       && Bar::parseStoredIndex ("M") == Bar::indexForPercent (100)
                       && Bar::parseStoredIndex ("L") == Bar::indexForPercent (100)
                       && Bar::parseStoredIndex ("2") == Bar::indexForPercent (100)
                       && Bar::parseStoredIndex ("junk") == -1,
                       "size: legacy storage migrates to 75/100");
                CHECK (std::abs (Bar::nameRightDesign ("DELAY") - 192.0f) < 8.0f
                       && Bar::nameRightDesign ("FREQUENCY SAVIOR") > 320.0f,
                       "size: name-right anchor matches lockup geometry");
                CHECK (Bar::fittedScaleForArea (1463, 914, 1520, 1040, 1.0f) < 0.82f
                       && Bar::fittedScaleForArea (3000, 2000, 1024, 640, 0.75f) == 0.75f,
                       "size: fit cap shrinks to screen, never grows");
                auto* bar = findSizeBar (ed.get());
                CHECK (bar != nullptr, "size: header buttons present");
                if (bar != nullptr)
                {
                    bar->selectPercent (100);
                    const auto btn = bar->buttonBoundsInOwner();
                    std::printf ("size: buttons at %d,%d %dx%d in %dx%d\n",
                                 btn.getX(), btn.getY(), btn.getWidth(),
                                 btn.getHeight(), ed->getWidth(), ed->getHeight());
                    CHECK (btn.getWidth() == Bar::buttonWidth
                           && btn.getHeight() == Bar::buttonHeight
                           && btn.getY() < 60 && btn.getX() > 150
                           && btn.getX() < 340,
                           "size: buttons sit in header right of the name");
                    CHECK (ed->getLocalBounds().contains (btn)
                           && ed->getWidth() == 880 && ed->getHeight() == 540,
                           "size: 100% is design size, buttons inside");
                    // 75% is exactly proportional in both axes.
                    bar->selectPercent (75);
                    CHECK (bar->currentPercent() == 75
                           && ed->getWidth() == 660 && ed->getHeight() == 405,
                           "size: 75% scales width and height alike");
                    CHECK (ed->getLocalBounds().contains (
                               bar->buttonBoundsInOwner())
                           && bar->buttonBoundsInOwner().getWidth()
                                  == Bar::buttonWidth,
                           "size: buttons stay fixed-size at 75%");
                    // Legacy steps land on 75, never smaller.
                    bar->selectPercent (50);
                    CHECK (bar->currentPercent() == 75
                           && ed->getWidth() == 660,
                           "size: legacy 50% migrates to 75%");
                    bar->selectPercent (25);
                    CHECK (bar->currentPercent() == 75,
                           "size: legacy 25% migrates to 75%");

                    // Whole-button hit area (Zeon 2026-12-16:
                    // "only the left part clicks"): every pixel
                    // column of both buttons, edges included,
                    // must hit the bar via the editor's own
                    // getComponentAt (z-order included), and a
                    // click anywhere on a button selects it.
                    auto deliverClick = [&] (juce::Point<int> ownerPos)
                    {
                        const auto local = (ownerPos - bar->getPosition()).toFloat();
                        juce::MouseEvent ev (
                            juce::Desktop::getInstance().getMainMouseSource(),
                            local, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f,
                            0.0f, 0.0f, bar, bar, juce::Time::getCurrentTime(),
                            local, juce::Time::getCurrentTime(), 1, false);
                        bar->mouseDown (ev);
                    };
                    ed->setVisible (true); // getComponentAt needs visible
                    bool allHit = true;
                    for (int cell = 0; cell < 2; ++cell)
                    {
                        const auto r = bar->cellBoundsInOwner (cell);
                        for (int x = r.getX(); x < r.getRight(); ++x)
                            for (int y : { r.getY(), r.getCentreY(),
                                           r.getBottom() - 1 })
                                if (ed->getComponentAt (x, y) != bar)
                                    allHit = false;
                    }
                    CHECK (allHit,
                           "size regression: whole of both buttons hits the bar");
                    // Click the far right edge of 100%, then the
                    // far left edge of 75%, then right edge of 75%.
                    auto r100 = bar->cellBoundsInOwner (1);
                    deliverClick ({ r100.getRight() - 1, r100.getCentreY() });
                    CHECK (bar->currentPercent() == 100 && ed->getWidth() == 880,
                           "size regression: right edge of 100% button works");
                    auto r75 = bar->cellBoundsInOwner (0);
                    deliverClick ({ r75.getX(), r75.getCentreY() });
                    CHECK (bar->currentPercent() == 75 && ed->getWidth() == 660,
                           "size regression: left edge of 75% button works");
                    r75 = bar->cellBoundsInOwner (0);
                    deliverClick ({ r75.getRight() - 1, r75.getBottom() - 1 });
                    CHECK (bar->currentPercent() == 75,
                           "size regression: right/bottom edge of 75% works");
                    r100 = bar->cellBoundsInOwner (1);
                    deliverClick (r100.getCentre());
                    CHECK (bar->currentPercent() == 100 && ed->getWidth() == 880,
                           "size regression: back to 100% by mouse");

                    // Host clamp/refusal fallback: effective %
                    // tells the truth, re-choosing the same step
                    // re-sends the size request.
                    ed->setSize (660, 405); // host stuck at 75%
                    CHECK (bar->effectivePercent() == 75
                           && bar->currentPercent() == 100,
                           "size: effective % reports host-clamped size");
                    bar->selectPercent (100); // same step = retry
                    CHECK (ed->getWidth() == 880 && bar->effectivePercent() == 100,
                           "size: re-choosing current step re-sends size");

                    // Host negotiation: resizable, limits, aspect.
                    CHECK (ed->isResizable()
                           && ed->getConstrainer() != nullptr
                           && ed->getConstrainer()->getMinimumWidth() == 660
                           && ed->getConstrainer()->getMaximumWidth() == 880
                           && std::abs (ed->getConstrainer()->getFixedAspectRatio()
                                        - 880.0 / 540.0) < 0.001,
                           "size: host limits 75%..100% fixed aspect");

                    // Hidden control (fixed-size plugin option):
                    // sizing still applies, nothing to click.
                    {
                        juce::Component dummy;
                        faflov::WindowSizeBar hidden;
                        hidden.attach (dummy, "test-hidden", 800, 500, "TEST",
                                       false, Bar::AnchorMode::scaled,
                                       1.0f, 0.9f, 37.0f, false);
                        CHECK (! hidden.isControlShown() && ! hidden.isVisible()
                               && ! hidden.hitTest (10, 10)
                               && dummy.getWidth() > 0,
                               "size: hidden control applies size, not clickable");
                    }
                }
            }
            auto menu = delayEd->buildPresetMenuForTest();
            int items = 0;
            for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
                if (it.getItem().itemID > 0) ++items;
            const int presets = (int) FaflovDelayAudioProcessor::getFactoryPresets().size();
            std::printf ("gui: preset menu leaf items = %d (presets %d)\n", items, presets);
            CHECK (items >= presets * 4, "gui: layered preset menu All + 3 axes");
            CHECK (delayEd->presetBoxTextForTest() == "Presets...",
                   "gui: preset box starts neutral");
            p.applyFactoryPreset (0);
            CHECK (p.getCurrentPresetName() == "Vocal Slapback (short)",
                   "gui: preset claim recorded");
            setParam (p, "feedback", 25.0f);
            CHECK (p.getCurrentPresetIndex() == -1,
                   "gui: manual tweak clears preset claim");

            // Satellite drag sets time (radial) and clears sync.
            setParam (p, "sync", 5.0f);
            auto& orbit = delayEd->orbitDisplayForTest();
            const float r500 = orbit.radiusForTime (500.0f);
            CHECK (std::abs (orbit.timeForRadius (r500) - 500.0f) < 1.0f,
                   "gui: orbit radius <-> time mapping round-trips");
            orbit.dragSatelliteToRadiusForTest (r500);
            std::printf ("gui: drag to 500ms radius -> time %.1f sync %.0f\n",
                         getParam (p, "timeMs"), getParam (p, "sync"));
            CHECK (std::abs (getParam (p, "timeMs") - 500.0f) < 2.0f,
                   "gui: satellite drag sets delay time");
            CHECK (getParam (p, "sync") < 0.5f,
                   "gui: satellite drag turns sync off (free time)");

            // In-loop labels; knob list A hides hp/drive/wow/output.
            CHECK (delayEd->knobLabelForTest ("lpHz") == "REPEAT TONE"
                       && delayEd->knobLabelForTest ("hpHz").isEmpty(),
                   "gui: tone labelled as repeat (in-loop), highpass knob hidden");
            CHECK (delayEd->knobLabelForTest ("drive").isEmpty()
                       && delayEd->knobLabelForTest ("feedback") == "REPEATS"
                       && delayEd->knobLabelForTest ("wow").isEmpty()
                       && delayEd->knobLabelForTest ("outputGain").isEmpty(),
                   "gui: plain labels, warmth/wow/output knobs hidden (knob list A)");

            // Shrink layout: label/value never touch knob body,
            // arc or ticks (all inside slider bounds), MIX glass
            // included - at design size and at 70%.
            CHECK (delayEd->controlTextClearOfControlsForTest(),
                   "gui: label/value clear of knobs+glass at 880x540");
            ed->setSize (616, 378); // 70%
            CHECK (delayEd->controlTextClearOfControlsForTest(),
                   "gui: label/value clear of knobs+glass at 70%");
            ed->setSize (880, 540);

            // TIME knob disabled while sync drives the time.
            setParam (p, "sync", 3.0f);
            delayEd->refreshForTest();
            CHECK (! delayEd->timeKnobEnabledForTest()
                       && delayEd->timeKnobAlphaForTest() < 0.9f,
                   "gui: TIME knob disabled+dimmed while sync on");
            setParam (p, "sync", 0.0f);
            delayEd->refreshForTest();
            CHECK (delayEd->timeKnobEnabledForTest(),
                   "gui: TIME knob enabled in free time");

            // Orbit: stray click (sun centre) starts no drag and
            // changes nothing; grabbing the satellite does not
            // jump on press, relative drag outward raises time.
            setParam (p, "timeMs", 375.0f);
            delayEd->refreshForTest();
            const auto centre = orbit.getLocalBounds().toFloat().getCentre();
            orbit.pressForTest (centre);
            CHECK (! orbit.isDraggingForTest(),
                   "gui: orbit stray click starts no drag");
            orbit.dragForTest (centre + juce::Point<float> (120.0f, 0.0f));
            orbit.releaseForTest();
            CHECK (std::abs (getParam (p, "timeMs") - 375.0f) < 1.0f,
                   "gui: orbit stray click does not jump time");
            const auto sat = orbit.satellitePosition();
            orbit.pressForTest (sat);
            CHECK (orbit.isDraggingForTest(),
                   "gui: orbit satellite grab starts drag");
            CHECK (std::abs (getParam (p, "timeMs") - 375.0f) < 1.0f,
                   "gui: orbit press does not jump time");
            const auto outward = (sat - centre)
                / juce::jmax (1.0f, sat.getDistanceFrom (centre));
            orbit.dragForTest (sat + outward * 40.0f);
            CHECK (getParam (p, "timeMs") > 400.0f,
                   "gui: orbit relative drag outward raises time");
            orbit.releaseForTest();
            CHECK (! orbit.isDraggingForTest(),
                   "gui: orbit release ends drag");

            // Wine-glass fader: press anywhere (incl. stem/foot)
            // must not jump the value; relative drag moves it.
            {
                auto findGlass = [] (auto&& self, juce::Component* c)
                    -> FaflovWheelSlider*
                {
                    for (auto* child : c->getChildren())
                    {
                        if (auto* s = dynamic_cast<FaflovWheelSlider*> (child))
                            if (s->isWineGlassDragEnabled())
                                return s;
                        if (auto* found = self (self, child))
                            return found;
                    }
                    return nullptr;
                };
                auto* glass = findGlass (findGlass, ed.get());
                CHECK (glass != nullptr, "gui: wine-glass drag opted in");
                if (glass != nullptr)
                {
                    const double mid = (glass->getMinimum()
                                        + glass->getMaximum()) * 0.5;
                    glass->setValue (mid, juce::sendNotificationSync);
                    const float footY = (float) glass->getHeight() * 0.9f;
                    glass->wineGlassDragStart (footY);
                    CHECK (std::abs (glass->getValue() - mid) < 1.0e-6,
                           "gui: wine-glass press does not jump value");
                    glass->wineGlassDragTo (footY - 20.0f);
                    CHECK (glass->getValue() > mid,
                           "gui: wine-glass drag up raises value");
                    glass->wineGlassDragTo (footY + 20.0f);
                    CHECK (glass->getValue() < mid,
                           "gui: wine-glass drag down lowers value");
                    glass->wineGlassDragEnd();
                }
            }
        }
        std::printf ("\n%d checks, %d failures\n", checks, failures);
        return failures == 0 ? 0 : 1;
    }

    // ---------------------------------------------------------- DSP tests
    // 1. Impulse echo lands at the set time, both channels.
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p); // 100 ms = 4800 samples, fb 0, mix 100
        auto c = runImpulse (p, 0.4, 0.8f, 0.8f);
        const int at = argPeakIn (c.l, 1000, 12000);
        std::printf ("echo at sample %d (expect 4800) peak %.3f\n",
                     at, peakIn (c.l, 4000, 5600));
        CHECK (std::abs (at - 4800) <= 2, "impulse echo at 100 ms");
        CHECK (peakIn (c.l, 4000, 5600) > 0.7f, "echo level preserved (fb 0)");
        CHECK (peakIn (c.l, 100, 4000) < 0.01f, "silence before echo");
        CHECK (c.finite, "echo output finite");
    }
    // 2. Feedback repeats decay geometrically at the right interval.
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "feedback", 50.0f);
        auto c = runImpulse (p, 0.8, 0.8f, 0.8f);
        const float e1 = peakIn (c.l, 4000, 5600);
        const float e2 = peakIn (c.l, 8800, 10400);
        const float e3 = peakIn (c.l, 13600, 15200);
        std::printf ("feedback echoes: %.3f %.3f %.3f (ratios %.2f %.2f)\n",
                     e1, e2, e3, e2 / e1, e3 / e2);
        CHECK (e2 < e1 && e3 < e2, "feedback repeats decay");
        CHECK (e2 / e1 > 0.32f && e2 / e1 < 0.62f, "decay ratio ~ feedback");
        CHECK (std::abs (argPeakIn (c.l, 8800, 10400) - 9600) <= 4,
               "second echo at 200 ms");
    }
    // 3. Ping-pong alternates sides.
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "pingPong", 1.0f);
        setParam (p, "feedback", 60.0f);
        auto c = runImpulse (p, 0.8, 0.8f, 0.0f); // left impulse only
        const float l1 = peakIn (c.l, 4000, 5600), r1 = peakIn (c.r, 4000, 5600);
        const float l2 = peakIn (c.l, 8800, 10400), r2 = peakIn (c.r, 8800, 10400);
        const float l3 = peakIn (c.l, 13600, 15200), r3 = peakIn (c.r, 13600, 15200);
        std::printf ("pingpong L/R: %.3f/%.3f %.3f/%.3f %.3f/%.3f\n",
                     l1, r1, l2, r2, l3, r3);
        CHECK (r1 > 0.6f && l1 < 0.05f, "ping-pong 1st echo opposite side");
        CHECK (l2 > 0.3f && r2 < 0.05f, "ping-pong 2nd echo back left");
        CHECK (r3 > 0.15f && l3 < 0.05f, "ping-pong 3rd echo right again");
    }
    // 4. Sync conversion (static + effective via no-playhead fallback).
    {
        CHECK (std::abs (FaflovDelayAudioProcessor::syncMsFor (2, 120.0) - 500.0f) < 0.1f,
               "sync 1/4 at 120 BPM = 500 ms");
        CHECK (std::abs (FaflovDelayAudioProcessor::syncMsFor (5, 120.0) - 375.0f) < 0.1f,
               "sync 1/8. at 120 BPM = 375 ms");
        CHECK (std::abs (FaflovDelayAudioProcessor::syncMsFor (6, 90.0) - 222.22f) < 0.5f,
               "sync 1/8T at 90 BPM = 222 ms");
        CHECK (FaflovDelayAudioProcessor::syncMsFor (1, 20.0) <= 2000.0f,
               "sync clamps to 2000 ms ceiling");
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "sync", 5.0f); // 1/8. ; no playhead -> 120 BPM
        runImpulse (p, 0.1, 0.0f, 0.0f);
        std::printf ("sync effective %.1f ms (expect 375)\n",
                     p.effectiveTimeMs.load());
        CHECK (std::abs (p.effectiveTimeMs.load() - 375.0f) < 1.0f,
               "sync effective time uses host BPM fallback 120");
    }
    // 5. Mix=0 and settled bypass are bit-transparent.
    {
        auto gen = [] (int i) { return 0.4f * std::sin (i * 0.11f)
                                      + 0.2f * std::sin (i * 0.031f); };
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "mix", 0.0f);
        setParam (p, "feedback", 70.0f);
        auto c = runSignal (p, 0.3, gen, gen);
        bool exact = true;
        for (int i = 0; i < (int) c.l.size(); ++i)
            if (c.l[(size_t) i] != gen (i)) exact = false;
        CHECK (exact, "Mix=0 bit-transparent");

        FaflovDelayAudioProcessor q;
        q.prepareToPlay (48000.0, 512);
        neutral (q);
        setParam (q, "bypass", 1.0f);
        setParam (q, "mix", 80.0f);
        auto c2 = runSignal (q, 0.3, gen, gen);
        exact = true;
        for (int i = 0; i < (int) c2.l.size(); ++i)
            if (c2.l[(size_t) i] != gen (i)) exact = false;
        CHECK (exact, "settled bypass bit-transparent");
    }
    // 6. Ducking lowers wet under sustained dry.
    {
        auto measure = [] (float duck)
        {
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            neutral (p);
            setParam (p, "timeMs", 250.0f);
            setParam (p, "feedback", 40.0f);
            setParam (p, "duck", duck);
            auto gen = [] (int i) { return 0.7f * std::sin (i * 0.065f); };
            auto c = runSignal (p, 1.5, gen, gen);
            return std::pair { rmsIn (c.l, 48000, 72000), p.duckDb.load() };
        };
        auto [rmsOff, dbOff] = measure (0.0f);
        auto [rmsOn, dbOn] = measure (100.0f);
        std::printf ("ducking wet RMS off %.4f on %.4f, meter %.1f dB\n",
                     rmsOff, rmsOn, dbOn);
        CHECK (rmsOn < rmsOff * 0.55, "ducking reduces wet under dry");
        CHECK (dbOn > 3.0f && dbOff < 0.5f, "duck meter reports reduction");
    }
    // 7. Loop filter darkens repeats; drive warms without blow-up.
    {
        auto echoPeak = [] (float lp, float drive)
        {
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            neutral (p);
            setParam (p, "lpHz", lp);
            setParam (p, "drive", drive);
            setParam (p, "feedback", 60.0f);
            // Bright burst: alternating sign (near Nyquist).
            auto c = runSignal (p, 0.5,
                [] (int i) { return i < 480 ? (i % 2 ? -0.6f : 0.6f) : 0.0f; },
                [] (int i) { return i < 480 ? (i % 2 ? -0.6f : 0.6f) : 0.0f; });
            return std::pair { rmsIn (c.l, 9600, 14400), c.finite };
        };
        auto [bright, fin1] = echoPeak (18000.0f, 0.0f);
        auto [dark, fin2] = echoPeak (800.0f, 0.0f);
        auto [warm, fin3] = echoPeak (6500.0f, 80.0f);
        std::printf ("repeat RMS bright %.5f dark %.5f warm %.5f\n",
                     bright, dark, warm);
        CHECK (dark < bright * 0.5, "feedback lowpass darkens repeats");
        CHECK (fin1 && fin2 && fin3 && warm > 0.0, "warmth drive finite, audible");
    }
    // 8. Extreme feedback bounded; NaN/Inf input recovers.
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "feedback", 92.0f);
        setParam (p, "drive", 100.0f);
        setParam (p, "mix", 100.0f);
        std::mt19937 rng (7);
        std::uniform_real_distribution<float> dist (-0.95f, 0.95f);
        std::vector<float> noise (48000);
        for (auto& v : noise) v = dist (rng);
        auto c = runSignal (p, 3.0,
            [&] (int i) { return i < 48000 ? noise[(size_t) i] : 0.0f; },
            [&] (int i) { return i < 48000 ? noise[(size_t) i] : 0.0f; });
        std::printf ("extreme feedback peak %.3f tail RMS %.5f\n",
                     c.peak, rmsIn (c.l, (int) c.l.size() - 24000, (int) c.l.size()));
        CHECK (c.finite && c.peak < 2.5f, "92% feedback + drive bounded");
        CHECK (rmsIn (c.l, (int) c.l.size() - 24000, (int) c.l.size()) < 0.2,
               "extreme feedback still decays");
    }
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "feedback", 60.0f);
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        buffer.clear();
        buffer.setSample (0, 0, std::numeric_limits<float>::quiet_NaN());
        buffer.setSample (1, 1, std::numeric_limits<float>::infinity());
        buffer.setSample (0, 2, 1.0e20f);
        p.processBlock (buffer, midi);
        bool finite = true;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
                if (! std::isfinite (buffer.getSample (ch, i))) finite = false;
        CHECK (finite, "NaN/Inf/huge input sanitised");
        auto c = runImpulse (p, 0.4, 0.8f, 0.8f);
        CHECK (c.finite && peakIn (c.l, 4000, 5600) > 0.5f,
               "echo works after poisoned input");
    }
    // 9. Time change glides without clicks (bounded sample delta).
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "feedback", 30.0f);
        auto gen = [] (int i) { return 0.5f * std::sin (i * 0.04f); };
        runSignal (p, 0.5, gen, gen);
        setParam (p, "timeMs", 900.0f); // big jump mid-stream
        // Phase-continuous generator (0.5 s = 24000 samples in):
        // restarting the sine would itself click and mask the test.
        auto gen2 = [] (int i) { return 0.5f * std::sin ((i + 24000) * 0.04f); };
        auto c = runSignal (p, 0.8, gen2, gen2);
        float maxDelta = 0.0f;
        for (size_t i = 1; i < c.l.size(); ++i)
            maxDelta = juce::jmax (maxDelta,
                                   std::abs (c.l[i] - c.l[i - 1]));
        std::printf ("time-jump max sample delta %.4f\n", maxDelta);
        CHECK (c.finite && maxDelta < 0.12f, "time glide has no click");
    }
    // 10. Knob list A migration: wow/outputGain parameter IDs
    // restored (batch F had deleted them) at their original
    // order positions, hidden from the editor, DSP intact; a
    // pre-batch-F state carrying them loads with values
    // honoured, and factory presets pin wow=0 / output=unity
    // while still landing their hidden drive/hp values.
    {
        FaflovDelayAudioProcessor p;
        CHECK (p.apvts.getParameter ("wow") != nullptr
               && p.apvts.getParameter ("outputGain") != nullptr,
               "wow/outputGain parameters restored (knob list A)");
        {
            juce::StringArray ids;
            for (auto* param : p.getParameters())
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                    ids.add (ranged->paramID);
            const juce::StringArray expected {
                "timeMs", "sync", "feedback", "lpHz", "hpHz", "pingPong",
                "mix", "duck", "wow", "drive", "outputGain", "bypass", "motion" };
            CHECK (ids == expected,
                   "parameter order matches pre-batch-F original");
        }
        // Every factory preset lands hidden values exactly.
        for (int i = 0; i < (int) FaflovDelayAudioProcessor::getFactoryPresets().size(); ++i)
        {
            const auto& preset = FaflovDelayAudioProcessor::getFactoryPresets()[(size_t) i];
            p.applyFactoryPreset (i);
            CHECK (std::abs (getParam (p, "drive") - preset.drive) < 0.01f
                       && std::abs (getParam (p, "hpHz") - preset.hpHz) < 0.5f
                       && std::abs (getParam (p, "wow")) < 0.01f
                       && std::abs (getParam (p, "outputGain")) < 0.01f,
                   "preset lands hidden drive/hp, pins wow=0 output=unity");
        }
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        auto xml = p.getXmlFromBinary (state.getData(), (int) state.getSize());
        CHECK (xml != nullptr, "state xml for migration test");
        if (xml != nullptr)
        {
            // Simulate a pre-batch-F project state: wow/outputGain
            // carry real values (edit the existing PARAM children).
            for (auto* child : xml->getChildIterator())
            {
                if (child->getStringAttribute ("id") == "wow")
                    child->setAttribute ("value", 55.0);
                if (child->getStringAttribute ("id") == "outputGain")
                    child->setAttribute ("value", 9.0);
            }
            juce::MemoryBlock migrated;
            p.copyXmlToBinary (*xml, migrated);
            FaflovDelayAudioProcessor q;
            q.prepareToPlay (48000.0, 512);
            q.setStateInformation (migrated.getData(), (int) migrated.getSize());
            CHECK (std::abs (getParam (q, "wow") - 55.0f) < 0.01f
                       && std::abs (getParam (q, "outputGain") - 9.0f) < 0.01f,
                   "old state wow/outputGain values honoured, not dropped");
            auto gen = [] (int i) { return 0.5f * std::sin (i * 0.09f); };
            auto c = runSignal (q, 0.5, gen, gen);
            CHECK (c.finite && c.peak < 3.0f,
                   "old state with wow/outputGain loads + finite");
        }
        // Hidden DSP still audible via parameter (automation path):
        // outputGain +6 dB roughly doubles the active level, and
        // wow=100 measurably moves the echo vs wow=0.
        {
            auto render = [] (float wow, float outDb)
            {
                FaflovDelayAudioProcessor r;
                r.prepareToPlay (48000.0, 512);
                neutral (r);
                setParam (r, "feedback", 40.0f);
                setParam (r, "mix", 50.0f);
                setParam (r, "wow", wow);
                setParam (r, "outputGain", outDb);
                auto gen = [] (int i) { return 0.5f * std::sin (i * 0.05f); };
                return runSignal (r, 1.0, gen, gen);
            };
            const auto base = render (0.0f, 0.0f);
            const auto hot = render (0.0f, 6.0f);
            const auto wowed = render (100.0f, 0.0f);
            const double ratio = rmsIn (hot.l, 24000, 48000)
                               / juce::jmax (1.0e-9, rmsIn (base.l, 24000, 48000));
            std::printf ("hidden outputGain +6dB rms ratio %.3f\n", ratio);
            CHECK (ratio > 1.8 && ratio < 2.2,
                   "hidden outputGain DSP audible (+6 dB ~= 2x)");
            double diff = 0.0;
            for (size_t i = 24000; i < base.l.size(); ++i)
                diff = juce::jmax (diff, (double) std::abs (wowed.l[i] - base.l[i]));
            std::printf ("hidden wow=100 max sample diff %.4f\n", diff);
            CHECK (wowed.finite && diff > 0.01,
                   "hidden wow DSP audible (read-offset wander)");
        }
    }
    // 11. Sample rates / block sizes.
    for (double sr : { 8000.0, 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (sr, 512);
        neutral (p);
        auto c = runImpulse (p, 0.35, 0.8f, 0.8f, sr, 64);
        const int expect = (int) std::round (0.1 * sr);
        const int at = argPeakIn (c.l, expect / 2, expect * 2);
        std::printf ("sr %.0f echo at %d (expect %d)\n", sr, at, expect);
        CHECK (c.finite && std::abs (at - expect) <= 3,
               "echo timing correct at sample rate");
    }
    for (int block : { 1, 7, 64, 512, 4096, 8192 })
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, block);
        neutral (p);
        setParam (p, "feedback", 45.0f);
        auto c = runImpulse (p, 0.5, 0.8f, 0.8f, 48000.0, block);
        CHECK (c.finite && peakIn (c.l, 4000, 5600) > 0.6f,
               "block size handled");
    }
    // 12. State round-trip + NaN state + preset apply (all presets).
    {
        FaflovDelayAudioProcessor p;
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        setParam (p, "timeMs", 432.0f);
        setParam (p, "sync", 5.0f);
        setParam (p, "feedback", 55.0f);
        setParam (p, "pingPong", 1.0f);
        setParam (p, "duck", 33.0f);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        FaflovDelayAudioProcessor q;
        q.prepareToPlay (48000.0, 512);
        q.setStateInformation (state.getData(), (int) state.getSize());
        CHECK (std::abs (getParam (q, "timeMs") - 432.0f) < 0.5f
               && std::abs (getParam (q, "sync") - 5.0f) < 0.01f
               && std::abs (getParam (q, "feedback") - 55.0f) < 0.5f
               && getParam (q, "pingPong") > 0.5f
               && std::abs (getParam (q, "duck") - 33.0f) < 0.5f,
               "state round-trip");

        // NaN in state is dropped, parameter keeps default.
        auto xml = FaflovDelayAudioProcessor::getXmlFromBinary (
            state.getData(), (int) state.getSize());
        CHECK (xml != nullptr, "state XML readable");
        if (xml != nullptr)
        {
            for (int i = 0; i < xml->getNumChildElements(); ++i)
            {
                auto* child = xml->getChildElement (i);
                if (child->getStringAttribute ("id") == "feedback")
                    child->setAttribute ("value", "nan");
            }
            juce::MemoryBlock bad;
            FaflovDelayAudioProcessor::copyXmlToBinary (*xml, bad);
            FaflovDelayAudioProcessor r;
            r.prepareToPlay (48000.0, 512);
            r.setStateInformation (bad.getData(), (int) bad.getSize());
            std::printf ("NaN state feedback %.1f (expect default 38)\n",
                         getParam (r, "feedback"));
            CHECK (std::isfinite (getParam (r, "feedback"))
                   && std::abs (getParam (r, "feedback") - 38.0f) < 0.5f,
                   "NaN state value dropped to default");
            auto c = runImpulse (r, 0.3, 0.5f, 0.5f);
            CHECK (c.finite, "finite after NaN state");
        }
    }
    {
        const auto& presets = FaflovDelayAudioProcessor::getFactoryPresets();
        CHECK (presets.size() == 8,
               "8 factory presets after batch F audit trim");
        int worship = 0;
        for (const auto& pr : presets)
            if (juce::String (pr.genre) == "Worship") ++worship;
        CHECK (worship >= 2, "worship presets kept");
        for (int i = 0; i < (int) presets.size(); ++i)
        {
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            setParam (p, "bypass", 1.0f);
            p.applyFactoryPreset (i);
            const auto& pr = presets[(size_t) i];
            const bool valuesOk =
                std::abs (getParam (p, "timeMs") - pr.timeMs) < 1.0f
                && std::abs (getParam (p, "sync") - pr.sync) < 0.01f
                && std::abs (getParam (p, "feedback") - pr.feedback) < 0.5f
                && std::abs (getParam (p, "mix") - pr.mix) < 0.5f
                && getParam (p, "bypass") < 0.5f
                && p.getCurrentPresetIndex() == i;
            auto gen = [] (int n) { return 0.5f * std::sin (n * 0.05f); };
            auto c = runSignal (p, 0.6, gen, gen);
            if (! (valuesOk && c.finite && c.peak < 2.0f))
                std::printf ("preset %d %s valuesOk %d finite %d peak %.3f\n",
                             i, pr.name, (int) valuesOk, (int) c.finite, c.peak);
            CHECK (valuesOk && c.finite && c.peak < 2.0f,
                   "preset applies + finite audio");
        }
    }
    // 13. Mono layout.
    {
        FaflovDelayAudioProcessor p;
        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add (juce::AudioChannelSet::mono());
        mono.outputBuses.add (juce::AudioChannelSet::mono());
        CHECK (p.isBusesLayoutSupported (mono), "mono layout supported");
        p.setPlayConfigDetails (1, 1, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        neutral (p);
        juce::AudioBuffer<float> buffer (1, 512);
        juce::MidiBuffer midi;
        float peakEcho = 0.0f;
        bool finite = true;
        for (int done = 0; done < 24000; done += 512)
        {
            buffer.clear();
            if (done == 0) buffer.setSample (0, 0, 0.8f);
            p.processBlock (buffer, midi);
            for (int i = 0; i < 512; ++i)
            {
                const float v = buffer.getSample (0, i);
                if (! std::isfinite (v)) finite = false;
                if (done + i > 4000 && done + i < 5600)
                    peakEcho = juce::jmax (peakEcho, std::abs (v));
            }
        }
        CHECK (finite && peakEcho > 0.6f, "mono echo works");
    }

    // ---- wet/dry audit (2026-12-14): Mix 0/50/100 measured ----
    // Impulse 0.8, 100 ms, feedback 0: dry peak at t=0 must read
    // 0.8/0.4/0 and the echo peak 0/~half/full (linear crossfade).
    {
        float dryPk[3], echoPk[3];
        const float mixes[3] = { 0.0f, 50.0f, 100.0f };
        for (int i = 0; i < 3; ++i)
        {
            FaflovDelayAudioProcessor p;
            p.prepareToPlay (48000.0, 512);
            neutral (p);
            setParam (p, "mix", mixes[i]);
            auto c = runImpulse (p, 0.4, 0.8f, 0.8f);
            dryPk[i] = std::abs (c.l[0]);
            echoPk[i] = peakIn (c.l, 4000, 5600);
        }
        std::printf ("wetdry-audit delay mix 0/50/100: dry %.3f/%.3f/%.3f echo %.3f/%.3f/%.3f\n",
                     dryPk[0], dryPk[1], dryPk[2], echoPk[0], echoPk[1], echoPk[2]);
        CHECK (dryPk[0] > 0.79f && dryPk[1] > 0.39f && dryPk[1] < 0.41f
               && dryPk[2] < 0.001f,
               "wetdry: delay dry scales 1/0.5/0 with Mix");
        CHECK (echoPk[0] < 0.001f && echoPk[2] > 0.7f
               && echoPk[1] / echoPk[2] > 0.45f && echoPk[1] / echoPk[2] < 0.55f,
               "wetdry: delay echo scales 0/0.5/1 with Mix");
    }
    std::printf ("\n%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
