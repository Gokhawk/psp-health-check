/* Which PSP this is, and what a healthy one of that model has.
 * Sources of the reference values: docs/REFERENCES.md */
#include <pspkernel.h>
int kuKernelGetModel(void);
#include "app.h"

static const Model models[] = { /* mAh, speakers, visible scan lines, UMD, Wi-Fi, built-in microphone */
    {"PSP", 0, 2, 0, 1, 1, 0},
    {"PSP-1000", 1800, 2, 0, 1, 1, 0},
    {"PSP-2000", 1200, 2, 0, 1, 1, 0},
    {"PSP-3000", 1200, 2, 1, 1, 1, 1},
    {"PSP Go", 930, 2, 0, 0, 1, 1},
    {"PSP Street", 900, 1, 0, 1, 0, 0}};
enum { MODELS = sizeof models / sizeof *models };
const Model *model = models;

/* the generation (01g, 02g, ...) minus one, -1: cannot be read. Custom firmware answers this for programs in user mode;
   without it the import stays unlinked, which has to be seen before the call */
static int generation(void)
{
#ifdef FAKE_MODEL
    return FAKE_MODEL;
#endif
    const unsigned *stub = (const unsigned *)(void *)kuKernelGetModel;
    if (stub[0] >> 26 != 2 && (stub[1] & 0xfc00003f) != 0x0c) /* neither a jump nor a syscall */
        return -1;
    return kuKernelGetModel();
}

void find_model(void)
{
    int g = generation(), sel = 3;
    switch (g) {
    case 0: model = &models[1]; break;
    case 1: model = &models[2]; break;
    case 2: case 3: case 6: case 8: model = &models[3]; break;
    case 4: model = &models[4]; break;
    case 10: model = &models[5]; break;
    default:
        while (!quit) { /* the user says it */
            unsigned p = pressed();
            if (p & PSP_CTRL_UP) sel = sel > 1 ? sel - 1 : MODELS - 1;
            if (p & PSP_CTRL_DOWN) sel = sel < MODELS - 1 ? sel + 1 : 1;
            if (p & PSP_CTRL_CROSS)
                break;
            header(T("Which PSP is this?", "Bu hangi PSP?"));
            for (int i = 1; i < MODELS; i++) {
                int y = 40 + (i - 1) * 34, on = i == sel;
                gfx_panel(12, y, 456, 30, 8, on ? C_PANEL2 : C_PANEL, on ? C_ACCENT : C_LINE);
                gfx_text(F_BOLD, 28, y + 7, on ? C_TEXT : C_DIM, "%s", models[i].name);
            }
            gfx_text(F_SMALL, 16, 214, C_DIM, "%s", T("The model could not be read. It is printed on the label at the back or in the battery bay.", "Model okunamadı. Arkadaki etikette ya da pil yuvasında yazar."));
            hint(12, B_CROSS, T("Continue", "Devam"));
            show();
        }
        model = &models[sel];
    }
    if (!model->umd) result[TEST_UMD].state = ABSENT;
    if (!model->wifi) result[TEST_WIFI].state = ABSENT;
    if (!model->mic) result[TEST_MIC].state = ABSENT;
    note("model %s (generation value %d%s)", model->name, g, g < 0 || model == models ? ", chosen by hand" : "");
}
