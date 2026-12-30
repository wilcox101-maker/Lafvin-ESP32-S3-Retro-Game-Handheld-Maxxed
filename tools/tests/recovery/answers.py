#!/usr/bin/env python3
"""Changes a COPY of the source tree (made by run.sh) so that the pages answer themselves in the emulator, which has no
buttons, and print what they say. Every "old" app opens Recovery mode, unless CRASHTEST makes the old launcher crash or HANGTEST the old game hang."""
import sys

root = sys.argv[1]


def edit(path, before, text, after_function=None):
    with open(root + "/" + path) as f:
        source = f.read()
    at = source.index(before, source.index(after_function) if after_function else 0)
    with open(root + "/" + path, "w") as f:
        f.write(source[:at] + text + source[at:])


edit("components/retro-go/rg_system.c", "    // The updater has no recovery page", """
#if !defined(CRASHTEST) && !defined(HANGTEST)
    enterRecoveryMode = strcmp(app.version, "old") == 0 && strcmp(RG_PROJECT_APP, "updater") != 0;
#endif
""")
# MENU is held at every start, and let go only where the console waits for that before it restarts
edit("components/retro-go/rg_input.c", "#ifdef RG_TARGET_SDL2", """#ifdef HANGTEST
    extern bool let_go;
    return let_go ? 0 : RG_KEY_MENU;
#endif
""", "uint32_t rg_input_read_gamepad(void)")
edit("components/retro-go/rg_system.c", "static void shutdown_cleanup(void)", "bool let_go = false;\n")
edit("components/retro-go/rg_system.c", "    rg_input_wait_for_key(RG_KEY_ALL, 0, -1);", "    let_go = true;\n")
edit("retro-core/main/main.c", "    RG_LOGI(\"configNs", """#ifdef HANGTEST
    printf("HANGTEST: the game hangs\\n");
    for (volatile int hangs = 1; hangs;) // the linker needs the emulators, so the compiler must not know that it never ends
        rg_task_delay(1000);
#endif
""")
edit("components/retro-go/rg_gui.c", "    int sel_old = -1;", """
    for (size_t i = 0; i < options_count; ++i)
        printf("DIALOG %s | %s\\n", title, options_const[i].label);
    static int asked;
    if (++asked > 12)
    {
        printf("TOO MANY DIALOGS\\n");
        fflush(stdout);
        while (1)
            rg_task_delay(1000);
    }
    {
        const char *last = options_count ? options_const[options_count - 1].label : "";
        int answer = 0;
        if (!strcmp(last, "No") || !strcmp(last, "OK"))
            answer = 1;
        else
            for (size_t i = 0; i < options_count; ++i)
                if (!strcmp(options_const[i].label, "Try again"))
                    answer = 3; // Choose another file
#ifdef HANGTEST
                else if (!strcmp(options_const[i].label, "Start the launcher"))
                    answer = options_const[i].arg;
#endif
        printf("DIALOG answered %d\\n", answer);
        fflush(stdout);
        return answer;
    }
""", "intptr_t rg_gui_dialog(const char *title")
edit("launcher/main/main.c", "    retro_loop();\n}", """
#ifdef HANGTEST
    printf("HANGTEST: launcher, cold %d\\n", app->isColdBoot);
    rg_system_switch_app("retro-core", "nes", "", 0);
#endif
#ifdef CRASHTEST
    if (strcmp(app->version, "old") == 0)
    {
        printf("CRASHTEST: started, cold %d\\n", app->isColdBoot);
        rg_task_delay(CRASHTEST * 1000);
        printf("CRASHTEST: crashing\\n");
        *(volatile int *)0 = 1;
    }
#endif
""")

# The emulator's target gets the kit's updater
with open(root + "/components/retro-go/targets/lafvin-qemu/config.h", "a") as f:
    f.write("""
#define RG_UPDATER_APPLICATION "updater"
#define RG_UPDATER_DOWNLOAD_LOCATION RG_STORAGE_ROOT "/retro-go/firmware"
#define RG_UPDATER_TARGET "lafvin-qemu"
""")
with open(root + "/components/retro-go/targets/lafvin-qemu/env.py", "a") as f:
    f.write("\nPROJECT_APPS['updater'][2] = 1048576\nDEFAULT_APPS = 'launcher retro-core updater'\n")
