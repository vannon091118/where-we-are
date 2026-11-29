#ifndef LONGTERM_JSON_H
#define LONGTERM_JSON_H

#include "simcore.h"

/* Bilanz einer Langzeit-Welt als JSON-Zeile. Die Seite liest sie; sie rechnet
   keine Zahl nach. */
void emit_longterm_view(const simcore_longterm_view_t *view);
/* Dieselbe Bilanz plus einen Ausschnitt der Jahressätze. offset und limit
   beziehen sich auf die geschriebenen Sätze, nicht auf das Startjahr. */
void emit_longterm_trace(const simcore_longterm_view_t *view,
                         const simcore_longterm_record_t *records,
                         uint32_t written, uint32_t offset, uint32_t limit);

#endif /* LONGTERM_JSON_H */
