#ifndef MAPVIEW_H
#define MAPVIEW_H

#include "Graph.h"
#include "DoublyLinkedList.h"

// ============================================================================
//  PRESENTATION ONLY — this file is COMPLETE. Do not edit it.
//
//  Contains no data structures and no algorithms. It exists so that the
//  demo screenshots look deliberate rather than like raw debug output.
//  Everything here is fixed-layout printf work.
//
//  The Ring Road is a closed cycle whose topology never changes, so the
//  diagram is hardcoded. Only the highlighting varies with the route.
// ============================================================================

// Ring Road diagram. Hubs on `route` are shown in [brackets].
// Pass route = nullptr to draw the bare ring.
void drawRingMap(const Graph& g, const DoublyLinkedList* route);

// One-line route chain:  Kalanki --6--> Balkhu --8--> Satdobato
void drawRouteChain(const Graph& g, const DoublyLinkedList& route, int totalTime);

// Boxed section heading, e.g.  == City Road Map ==
void drawHeading(const char* title);

// Horizontal rule of the given width.
void drawRule(int width);

#endif
