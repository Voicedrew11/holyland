/* Mod packages and the mods folder's changes (port/platform/mods_install.cpp): installing a .hlmod file, removing a
   mod, and carrying both out at the next start.

   A .hlmod file is a zip of one mod: either its folder's contents at the top (mod.json, files/, text.json, bin/, ...)
   or one folder holding them (hello/mod.json ...). A package needs a mod.json, a files/ folder or a text.json at its
   top. The mod's id (its folder's name in the mods folder) is that one folder's name, else the file's name without
   .hlmod; letters, digits, '-', '_' and '.' are kept, anything else becomes '-'.

   Nothing in use is changed while Holyland runs (a mod's plugin is loaded, its pictures read as they are needed):
     - a new mod is unpacked straight to <mods>/<id>; it is applied from the next start;
     - an update of a mod that is there waits as <mods>/.update-<id> and takes its place at the next start;
     - a removed mod is marked (<mods>/<id>/.remove) and its folder deleted at the next start.
   port_mods_tidy does the waiting changes, before the mods folder is read (port_mods_scan).

   Plain C for the game; C++ underneath. The launcher may use it too (a link from the mods site, later). Any thread,
   one call at a time per mods folder. */
#ifndef PORT_MODS_INSTALL_H
#define PORT_MODS_INSTALL_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PORT_MOD_PACKAGE_OK,
    PORT_MOD_PACKAGE_UNREADABLE,   /* not a zip, damaged, or packed in a way it cannot read */
    PORT_MOD_PACKAGE_NOT_A_MOD,    /* no mod.json, files/ or text.json at its top */
    PORT_MOD_PACKAGE_UNSAFE,       /* a path that would leave the mod's folder ("../", "/", "C:") */
    PORT_MOD_PACKAGE_NEWER_API,    /* its mod.json's "api" is newer than this Holyland's */
    PORT_MOD_PACKAGE_NO_FOLDER,    /* no mods folder this run (--mods none) */
    PORT_MOD_PACKAGE_WRITE_FAILED, /* the mods folder could not be written */
} PortModPackageResult;

/* What a package holds, from its mod.json (a package without one: the id for its name, the rest empty) */
typedef struct {
    char id[64];
    char name[128];
    char version[32];
    char author[128];
    char description[640];
    int api;         /* the API major it needs, 0 none */
    int has_plugin;  /* it names a plugin for some system */
    int replaces;    /* a mod of that id is in the mods folder: installing updates it at the next start */
    long long bytes; /* its files' size unpacked */
} PortModPackage;

/* Looks inside a package at `path` (UTF-8) without installing it: *out filled when OK (replaces: as against
   mods_folder, which may be NULL) */
PortModPackageResult port_mod_package_read(const char *path, const char *mods_folder, PortModPackage *out);

/* Installs it into mods_folder (NULL or "": PORT_MOD_PACKAGE_NO_FOLDER), as the top of this header says; *out (may
   be NULL) as port_mod_package_read's */
PortModPackageResult port_mod_package_install(const char *path, const char *mods_folder, PortModPackage *out);

/* What went wrong, for the player ("It is not a Holyland mod: ..."); "" for OK */
const char *port_mod_package_problem(PortModPackageResult result);

/* A mod's folder marked to be deleted at the next start (removed 1), or unmarked (0); 0 when the mark could not be
   written or taken away */
int port_mod_mark_removed(const char *mod_folder, int removed);
int port_mod_marked_removed(const char *mod_folder);

/* An update of the mod of that id waits in mods_folder (installed this run, applied at the next start) */
int port_mod_update_waiting(const char *mods_folder, const char *id);

/* The waiting changes in mods_folder done: updates put in place, marked mods deleted, half-unpacked ones cleared.
   At start, before port_mods_scan reads the folder. What it does goes to the log ("[mods] ..."). */
void port_mods_tidy(const char *mods_folder);

#ifdef __cplusplus
}
#endif

#endif
