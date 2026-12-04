/* What the game code may ask of the disc's data archive (port/platform/disc.c). Releases differ in which members
   their archives hold: the Japanese release has no title\logo2.tm2 (docs/port/DISCS.md). */
#ifndef PORT_DISC_MEMBERS_H
#define PORT_DISC_MEMBERS_H

/* Whether the archive played from has a member ("title/logo2.tm2", '/' or '\', any case) */
int port_disc_has_member(const char *name);

#endif
