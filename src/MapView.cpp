// ============================================================================
//  MapView — presentation layer. COMPLETE. Do not edit.
//
//  No data structures, no algorithms. Pure fixed-layout output so that the
//  demo reads as deliberate rather than as raw debug printing.
//
//  All output is strictly ASCII: the Windows console codepage renders
//  box-drawing characters and em-dashes as mojibake.
// ============================================================================
#include "../include/MapView.h"
#include <iostream>
#include <cstdio>
#include <cstring>
using namespace std;

// --- Ring Road hub ids, in the fixed diagram positions below ---------------
//  Ring cycle: Kalanki - Balkhu - Satdobato - Koteshwor - Tinkune
//              - Chabahil - Gongabu - Balaju - back to Kalanki
static const int RING_BALAJU    = 3;
static const int RING_GONGABU   = 9;
static const int RING_CHABAHIL  = 4;
static const int RING_KALANKI   = 1;
static const int RING_TINKUNE   = 12;
static const int RING_BALKHU    = 13;
static const int RING_SATDOBATO = 10;
static const int RING_KOTESHWOR = 2;

static const int SLOT_W = 11;   // widest ring hub is "Satdobato" (9) + 2 brackets

// Render one hub into a fixed-width, centred slot. Highlighted hubs get
// [brackets]. Fixed width is what keeps the diagram aligned when the route
// changes which hubs are bracketed.
static void slot(char* out, const Graph& g, int hub, const DoublyLinkedList* route) {
    char tmp[64];
    const char* name = g.hubName(hub);
    bool on = (route != nullptr) && route->contains(hub);

    if (on) snprintf(tmp, sizeof tmp, "[%s]", name);
    else    snprintf(tmp, sizeof tmp, "%s", name);

    int len = (int)strlen(tmp);
    if (len > SLOT_W) len = SLOT_W;             // defensive truncation

    int lpad = (SLOT_W - len) / 2; if (lpad < 0) lpad = 0;
    int rpad = SLOT_W - len - lpad; if (rpad < 0) rpad = 0;

    int i = 0;
    for (int k = 0; k < lpad; ++k) out[i++] = ' ';
    for (int k = 0; k < len;  ++k) out[i++] = tmp[k];
    for (int k = 0; k < rpad; ++k) out[i++] = ' ';
    out[i] = '\0';
}

static const char* BAR = "     |     ";   // SLOT_W wide, pipe centred
static const char* GAP = "           ";   // SLOT_W wide, blank

void drawRingMap(const Graph& g, const DoublyLinkedList* route) {
    char b[32], go[32], c[32], k[32], t[32], bk[32], s[32], ko[32];
    slot(b,  g, RING_BALAJU,    route);
    slot(go, g, RING_GONGABU,   route);
    slot(c,  g, RING_CHABAHIL,  route);
    slot(k,  g, RING_KALANKI,   route);
    slot(t,  g, RING_TINKUNE,   route);
    slot(bk, g, RING_BALKHU,    route);
    slot(s,  g, RING_SATDOBATO, route);
    slot(ko, g, RING_KOTESHWOR, route);

    cout << "\n";
    cout << "    " << b  << "-----" << go  << "-----" << c  << "\n";
    cout << "    " << BAR << "     " << GAP << "     " << BAR << "\n";
    cout << "    " << k  << "     " << GAP << "     " << t  << "\n";
    cout << "    " << BAR << "     " << GAP << "     " << BAR << "\n";
    cout << "    " << bk << "-----" << s   << "-----" << ko << "\n";
    cout << "\n";
    if (route != nullptr)
        cout << "    [ ] = on route      (Ring Road; spokes not shown)\n\n";
    else
        cout << "    Ring Road only; radial spokes not shown\n\n";
}

void drawRouteChain(const Graph& g, const DoublyLinkedList& route, int totalTime) {
    const RouteNode* n = route.headNode();
    if (n == nullptr) { cout << "    (empty route)\n"; return; }

    // Wrap at ~72 columns so long routes don't smear across the terminal.
    int col = 4;
    cout << "    ";
    while (n != nullptr) {
        const char* name = g.hubName(n->hubId);
        int nameLen = (int)strlen(name);

        if (col + nameLen > 72 && col > 4) {     // wrap before overflowing
            cout << "\n        ";
            col = 8;
        }
        cout << name;
        col += nameLen;

        if (n->next != nullptr) {
            int w = g.edgeWeight(n->hubId, n->next->hubId);
            char link[24];
            if (w >= 0) snprintf(link, sizeof link, " --%d--> ", w);
            else        snprintf(link, sizeof link, " --?--> ");
            cout << link;
            col += (int)strlen(link);
        }
        n = n->next;
    }
    cout << "\n\n    Total: " << totalTime << " min across "
         << route.size() << " hubs\n";
}

void drawHeading(const char* title) {
    int len = (int)strlen(title);
    cout << "\n== " << title << " ";
    for (int i = 0; i < 44 - len; ++i) cout << '=';
    cout << "\n\n";
}

void drawRule(int width) {
    for (int i = 0; i < width; ++i) cout << '-';
    cout << "\n";
}
