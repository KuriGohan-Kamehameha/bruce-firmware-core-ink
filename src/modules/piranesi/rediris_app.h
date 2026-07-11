#ifndef __REDIRIS_APP_H__
#define __REDIRIS_APP_H__

// Piranesi Red Iris client (CoreInk).
// Connects to the Red Iris Node-RED endpoint (default kulfi:1880), presents the
// /info and /status data, and lets the user issue the mirrored /control
// shortcuts. Host/port are runtime-editable and persisted to LittleFS.
void redirisApp(void);

#endif // __REDIRIS_APP_H__
