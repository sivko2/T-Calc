#ifndef TCALC_TERMINAL_HPP
#define TCALC_TERMINAL_HPP

#include <string>
#include <termios.h>

// Codes of special keys (values are above the ASCII range)
enum KeyCode
{
    TK_NONE = 0,         // No key
    TK_ENTER = 1000,     // Enter / Return
    TK_ESCAPE,           // Escape
    TK_BACKSPACE,        // Backspace
    TK_DELETE,           // Delete
    TK_TAB,              // Tab
    TK_UP,               // Arrow up
    TK_DOWN,             // Arrow down
    TK_LEFT,             // Arrow left
    TK_RIGHT,            // Arrow right
    TK_BACKTAB,          // Shift+Tab
    TK_PAGE_UP,          // Page Up
    TK_PAGE_DOWN,        // Page Down
    TK_HOME,             // Home
    TK_END,              // End
    TK_F8,               // Function key F8
    TK_F9,               // Function key F9
    TK_F10               // Function key F10
};

// Kind of an input event
enum class EventType
{
    None,                // No event
    Key,                 // Keyboard key
    Mouse,               // Mouse button or motion
    Resize               // Terminal was resized
};

// One input event read from the terminal
struct InputEvent
{
    EventType type = EventType::None;   // Event kind
    int key = TK_NONE;                  // Key code (ASCII character or KeyCode)
    int x = 0;                          // Mouse column (0-based)
    int y = 0;                          // Mouse row (0-based)
    int button = 0;                     // Mouse button (0 = left, 1 = middle, 2 = right, 3 = none)
    bool pressed = false;               // True on mouse press, false on release
    bool motion = false;                // True when the mouse event is a motion event
    int wheel = 0;                      // Mouse wheel direction (-1 = up, 1 = down, 0 = no wheel)
};

// Raw-mode terminal with alternate screen, mouse reporting and input decoding
class Terminal
{
public:
    Terminal();
    ~Terminal();

    /*
     * Switches the terminal to raw mode, alternate screen and mouse reporting.
     *
     * Returns: True on success, false if stdin/stdout is not a terminal.
     */
    bool open();

    /*
     * Restores the original terminal state and returns to the OS screen.
     */
    void close();

    /*
     * Queries the current terminal size.
     *
     * Parameters:
     * - width: Receives the number of columns.
     * - height: Receives the number of rows.
     */
    void getSize(int &width, int &height) const;

    /*
     * Writes raw data to the terminal.
     *
     * Parameters:
     * - data: Bytes to write.
     */
    void write(const std::string &data) const;

    /*
     * Waits for and decodes the next input event.
     *
     * Parameters:
     * - event: Receives the decoded event.
     * - timeoutMs: Maximum wait time in milliseconds (-1 waits forever).
     *
     * Returns: True if an event was decoded, false on timeout or interruption.
     */
    bool readEvent(InputEvent &event, int timeoutMs);

    /*
     * Tells whether a termination signal was received.
     *
     * Returns: True if the application should quit.
     */
    static bool quitRequested();

private:
    // Result of decoding the beginning of the input buffer
    enum class ParseResult
    {
        Event,           // A complete event was decoded
        Ignored,         // A complete but unsupported sequence was skipped
        Incomplete       // More bytes are needed
    };

    /*
     * Decodes events from the input buffer.
     *
     * Parameters:
     * - event: Receives the decoded event.
     * - force: Treat incomplete sequences as final (lone ESC becomes Escape key).
     *
     * Returns: True if an event was decoded.
     */
    bool parseBuffer(InputEvent &event, bool force);

    /*
     * Decodes one sequence from the start of the input buffer.
     *
     * Parameters:
     * - event: Receives the decoded event.
     * - consumed: Receives the number of bytes used.
     *
     * Returns: Decoding result.
     */
    ParseResult parseSequence(InputEvent &event, size_t &consumed) const;

    /*
     * Reads all currently available bytes into the input buffer.
     *
     * Returns: True if at least one byte was read.
     */
    bool readAvailable();

    struct termios originalSettings;    // Terminal settings before open()
    bool active;                        // True while raw mode is active
    std::string inputBuffer;            // Bytes read but not yet decoded
};

#endif
