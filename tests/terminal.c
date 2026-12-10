/* Exercise the same terminal as the SSH client, with deterministic remote output. */
#include "../src/backend.c"
#include <stdio.h>

void check(int ok, const char *problem);

static void remote_output(const char *text)
{
    vterm_input_write(session.vterm, text, strlen(text));
    vterm_screen_flush_damage(session.screen);
}

static void scrollback_test(void)
{
    uint8_t cells[PT_GRID_COLS * PT_CELL_BYTES];
    PtFrame frame;
    remote_output("1\r\n2\r\n3\r\n4");
    check(pt_dispatch(PT_SCROLL, NULL, 0, 1) == 1, "Could not enter scrollback");
    pt_dispatch(PT_DAMAGE, &frame, 0, 0);
    remote_output("\033[H!");
    pt_dispatch(PT_DAMAGE, &frame, 0, 0);
    check(frame.history_offset == 1 && pt_le32(frame.rows) == 2 &&
          pt_dispatch(PT_ROW, cells, sizeof(cells), 1) == PT_OK && cells[0] == '!',
          "Edited live row did not redraw at its scrollback position");

    remote_output("\033[H@\033[3;1H\r\n5");
    pt_dispatch(PT_DAMAGE, &frame, 0, 0);
    check(frame.history_offset == 2 && (pt_le32(frame.rows) & 2) &&
          pt_dispatch(PT_ROW, cells, sizeof(cells), 1) == PT_OK && cells[0] == '@',
          "Edited row lost its redraw when captured in history");
    pt_dispatch(PT_LIVE, NULL, 0, 0);
}

static void check_first_column(const char *expected, const char *message)
{
    uint8_t cells[PT_GRID_COLS * PT_CELL_BYTES];
    for (unsigned row = 0; expected[row]; row++) {
        check(pt_dispatch(PT_ROW, cells, sizeof(cells), row) == PT_OK, message);
        uint32_t code = pt_le32(cells) & PT_CELL_CODE_MASK;
        check((code ? code : ' ') == (uint8_t)expected[row], message);
    }
}

static void screen_scroll_test(void)
{
    check(pt_dispatch(PT_RESIZE, NULL, 4, 8) == PT_OK, "Could not resize test screen");
    remote_output("\033[2J\033[HA\r\nB\r\nC\r\nD\r\nE\r\nF\r\nG\r\nH\r\nI");
    check_first_column("FGHI", "Full-screen scroll changed row order");
    check(pt_dispatch(PT_SCROLL, NULL, 0, 2) == 2, "Could not read rotated scrollback");
    check_first_column("DEFG", "Full-screen scroll changed history order");
    pt_dispatch(PT_LIVE, NULL, 0, 0);

    remote_output("\033[2T");
    check_first_column("  FG", "Reverse scroll changed row order");
    remote_output("\033[H1\033[2;1H2\033[2;3r\033[S\033[r\033[3;1H3");
    check_first_column("1F3G", "Scrolling between margins changed other rows");

    remote_output("\033[?1049h\033[Hk\r\nl\r\nm\r\nn\r\no");
    check(pt_dispatch(PT_RESIZE, NULL, 4, 9) == PT_OK, "Could not resize alternate screen");
    check_first_column("lmno", "Resize lost scrolled alternate-screen content");
    remote_output("\033[?1049l");
    check_first_column("1F3G", "Resize lost scrolled primary-screen content");
}

static void colors_test(void)
{
    uint8_t before[PT_GRID_COLS * PT_CELL_BYTES], after[sizeof(before)];
    remote_output("\033[HT\033[31mR");
    check(pt_dispatch(PT_ROW, before, sizeof(before), 0) == PT_OK &&
          (pt_le32(before) & CELL_DEFAULT_FG) && !(pt_le32(before + PT_CELL_BYTES) & CELL_DEFAULT_FG),
          "Could not create default and ANSI color cells");
    PtAppearance next = session.appearance;
    next.text[0] = 9;
    check(pt_dispatch(PT_APPEARANCE, &next, session.rows, session.cols) == PT_OK &&
          pt_dispatch(PT_ROW, after, sizeof(after), 0) == PT_OK &&
          !memcmp(before, after, 2 * PT_CELL_BYTES), "Saving appearance changed cell colors");
}

static void input_test(void)
{
    uint8_t line[] = {'a', 0xe9}, bytes[64];
    check(pt_dispatch(PT_INPUT_LINE, line, sizeof(line), PT_CTRL) == PT_OK &&
          take(&session.typed, bytes, sizeof(bytes)) == 4 && !memcmp(bytes, "\001\303\251\r", 4),
          "Line submission lost Ctrl, UTF-8 text, or Enter");

    /* Leave room in both ends of the queue so a failed batch also exercises compaction. */
    for (unsigned i = 0; i < NET_BUFFER - sizeof(bytes); i++)
        check(pt_dispatch(PT_INPUT, NULL, 0, 'x') == PT_OK, "Could not fill the input queue");
    take(&session.typed, bytes, sizeof(bytes));
    uint32_t queued = session.typed.count;
    uint8_t long_line[PT_LINE_MAX];
    memset(long_line, 'y', sizeof(long_line));
    check(pt_dispatch(PT_INPUT_LINE, long_line, sizeof(long_line), 0) == PT_ERROR &&
          session.typed.count == queued, "A rejected line changed the queue length");
    for (unsigned i = 0; i < queued; i++)
        check(session.typed.bytes[session.typed.start + i] == 'x', "A rejected line changed queued data");
    check(pt_dispatch(PT_INPUT_LINE, long_line, 96, 0) == PT_OK, "A fitting line was rejected");
}

void terminal_test(void)
{
    session.rows = 3;
    session.cols = 8;
    session.appearance = pt_appearance_default();
    check(!terminal_open(&session), "Could not open the test terminal");
    scrollback_test();
    colors_test();
    screen_scroll_test();
    input_test();
    pt_dispatch(PT_STOP, NULL, 0, 0);
    puts("Verified screen scrolling and resize, scrollback redraw, terminal colors, and line submission");
}
