#include "terminal.hpp"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

// Time in milliseconds to wait for the rest of an escape sequence
static const int ESCAPE_WAIT_MS = 30;

// Maximum accepted length of an escape sequence before it is discarded
static const size_t MAX_SEQUENCE_LENGTH = 32;

// Escape sequence entering the alternate screen, hiding the cursor, disabling autowrap and enabling mouse
static const char *const ENTER_SEQUENCE_ptr = "\x1b[?1049h\x1b[?25l\x1b[?7l\x1b[?1000h\x1b[?1003h\x1b[?1006h\x1b[0m\x1b[2J";

// Escape sequence restoring the terminal to its normal state
static const char *const LEAVE_SEQUENCE_ptr = "\x1b[?1006l\x1b[?1003l\x1b[?1000l\x1b[?7h\x1b[0m\x1b[?25h\x1b[?1049l";

// Set by the SIGWINCH handler when the terminal size changes
static volatile sig_atomic_t g_resizePending = 0;

// Set by termination signal handlers when the application must quit
static volatile sig_atomic_t g_quitRequested = 0;

// Terminal that is restored when the process exits
static Terminal *g_activeTerminal_ptr = nullptr;

/*
 * Signal handler for terminal resize.
 *
 * Parameters:
 * - signalNumber: Received signal (unused).
 */
static void onResizeSignal(int signalNumber)
{
    (void)signalNumber;
    g_resizePending = 1;
}

/*
 * Signal handler for termination signals.
 *
 * Parameters:
 * - signalNumber: Received signal (unused).
 */
static void onQuitSignal(int signalNumber)
{
    (void)signalNumber;
    g_quitRequested = 1;
}

/*
 * Restores the terminal when the process exits.
 */
static void restoreAtExit()
{
    if (g_activeTerminal_ptr != nullptr)
    {
        g_activeTerminal_ptr->close();
    }
}

/*
 * Installs a signal handler without SA_RESTART so that poll() gets interrupted.
 *
 * Parameters:
 * - signalNumber: Signal to handle.
 * - handler_ptr: Handler function.
 */
static void installSignal(int signalNumber, void (*handler_ptr)(int))
{
    struct sigaction action;
    action.sa_handler = handler_ptr;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    sigaction(signalNumber, &action, nullptr);
}

/*
 * Creates an inactive terminal object.
 */
Terminal::Terminal() : originalSettings(), active(false)
{
}

/*
 * Restores the terminal if it is still active.
 */
Terminal::~Terminal()
{
    close();
}

/*
 * Switches the terminal to raw mode, alternate screen and mouse reporting.
 *
 * Returns: True on success, false if stdin/stdout is not a terminal.
 */
bool Terminal::open()
{
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
    {
        return false;
    }

    if (tcgetattr(STDIN_FILENO, &originalSettings) != 0)
    {
        return false;
    }

    struct termios raw = originalSettings;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= CS8;
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0)
    {
        return false;
    }

    active = true;
    g_activeTerminal_ptr = this;
    std::atexit(restoreAtExit);
    installSignal(SIGWINCH, onResizeSignal);
    installSignal(SIGTERM, onQuitSignal);
    installSignal(SIGHUP, onQuitSignal);
    installSignal(SIGINT, onQuitSignal);
    write(ENTER_SEQUENCE_ptr);

    return true;
}

/*
 * Restores the original terminal state and returns to the OS screen.
 */
void Terminal::close()
{
    if (!active)
    {
        return;
    }

    write(LEAVE_SEQUENCE_ptr);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalSettings);
    active = false;

    if (g_activeTerminal_ptr == this)
    {
        g_activeTerminal_ptr = nullptr;
    }
}

/*
 * Queries the current terminal size.
 *
 * Parameters:
 * - width: Receives the number of columns.
 * - height: Receives the number of rows.
 */
void Terminal::getSize(int &width, int &height) const
{
    struct winsize size;
    width = 80;
    height = 24;

    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0 && size.ws_row > 0)
    {
        width = size.ws_col;
        height = size.ws_row;
    }
}

/*
 * Writes raw data to the terminal.
 *
 * Parameters:
 * - data: Bytes to write.
 */
void Terminal::write(const std::string &data) const
{
    size_t offset = 0;

    while (offset < data.size())
    {
        ssize_t written = ::write(STDOUT_FILENO, data.data() + offset, data.size() - offset);

        if (written < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            return;
        }

        offset += static_cast<size_t>(written);
    }
}

/*
 * Tells whether a termination signal was received.
 *
 * Returns: True if the application should quit.
 */
bool Terminal::quitRequested()
{
    return g_quitRequested != 0;
}

/*
 * Reads all currently available bytes into the input buffer.
 *
 * Returns: True if at least one byte was read.
 */
bool Terminal::readAvailable()
{
    char chunk[256];
    bool gotData = false;

    while (true)
    {
        ssize_t count = ::read(STDIN_FILENO, chunk, sizeof(chunk));

        if (count <= 0)
        {
            break;
        }

        inputBuffer.append(chunk, static_cast<size_t>(count));
        gotData = true;
    }

    return gotData;
}

/*
 * Waits for and decodes the next input event.
 *
 * Parameters:
 * - event: Receives the decoded event.
 * - timeoutMs: Maximum wait time in milliseconds (-1 waits forever).
 *
 * Returns: True if an event was decoded, false on timeout or interruption.
 */
bool Terminal::readEvent(InputEvent &event, int timeoutMs)
{
    event = InputEvent();

    if (g_resizePending)
    {
        g_resizePending = 0;
        event.type = EventType::Resize;

        return true;
    }

    if (parseBuffer(event, false))
    {
        return true;
    }

    struct pollfd descriptor;
    descriptor.fd = STDIN_FILENO;
    descriptor.events = POLLIN;
    descriptor.revents = 0;
    int ready = poll(&descriptor, 1, inputBuffer.empty() ? timeoutMs : ESCAPE_WAIT_MS);

    if (ready < 0)
    {
        if (g_resizePending)
        {
            g_resizePending = 0;
            event.type = EventType::Resize;

            return true;
        }

        return false;
    }

    if (ready == 0)
    {
        // Nothing more arrived, so a pending partial sequence is final
        return parseBuffer(event, true);
    }

    readAvailable();

    if (parseBuffer(event, false))
    {
        return true;
    }

    // Give the rest of a split escape sequence a short time to arrive
    descriptor.revents = 0;

    if (poll(&descriptor, 1, ESCAPE_WAIT_MS) > 0)
    {
        readAvailable();
    }

    return parseBuffer(event, true);
}

/*
 * Decodes events from the input buffer.
 *
 * Parameters:
 * - event: Receives the decoded event.
 * - force: Treat incomplete sequences as final (lone ESC becomes Escape key).
 *
 * Returns: True if an event was decoded.
 */
bool Terminal::parseBuffer(InputEvent &event, bool force)
{
    while (!inputBuffer.empty())
    {
        size_t consumed = 0;
        ParseResult result = parseSequence(event, consumed);

        if (result == ParseResult::Incomplete)
        {
            if (!force)
            {
                return false;
            }

            if (inputBuffer.size() == 1 && inputBuffer[0] == '\x1b')
            {
                inputBuffer.clear();
                event.type = EventType::Key;
                event.key = TK_ESCAPE;

                return true;
            }

            inputBuffer.clear();

            return false;
        }

        inputBuffer.erase(0, consumed);

        if (result == ParseResult::Event)
        {
            return true;
        }
    }

    return false;
}

/*
 * Decodes one sequence from the start of the input buffer.
 *
 * Parameters:
 * - event: Receives the decoded event.
 * - consumed: Receives the number of bytes used.
 *
 * Returns: Decoding result.
 */
Terminal::ParseResult Terminal::parseSequence(InputEvent &event, size_t &consumed) const
{
    const std::string &buffer = inputBuffer;
    unsigned char first = static_cast<unsigned char>(buffer[0]);

    if (first != 0x1b)
    {
        consumed = 1;
        event.type = EventType::Key;

        if (first == '\r' || first == '\n')
        {
            event.key = TK_ENTER;
        }
        else if (first == 127 || first == 8)
        {
            event.key = TK_BACKSPACE;
        }
        else if (first == '\t')
        {
            event.key = TK_TAB;
        }
        else if (first >= 32 && first < 127)
        {
            event.key = first;
        }
        else
        {
            return ParseResult::Ignored;
        }

        return ParseResult::Event;
    }

    if (buffer.size() < 2)
    {
        return ParseResult::Incomplete;
    }

    if (buffer[1] == '[')
    {
        if (buffer.size() < 3)
        {
            return ParseResult::Incomplete;
        }

        if (buffer[2] == '<')
        {
            // SGR mouse report: ESC [ < button ; x ; y (M|m)
            size_t end = buffer.find_first_of("Mm", 3);

            if (end == std::string::npos)
            {
                if (buffer.size() > MAX_SEQUENCE_LENGTH)
                {
                    consumed = buffer.size();

                    return ParseResult::Ignored;
                }

                return ParseResult::Incomplete;
            }

            consumed = end + 1;
            int code = 0;
            int column = 0;
            int row = 0;
            std::string body = buffer.substr(3, end - 3);

            if (std::sscanf(body.c_str(), "%d;%d;%d", &code, &column, &row) != 3)
            {
                return ParseResult::Ignored;
            }

            event.type = EventType::Mouse;
            event.x = column - 1;
            event.y = row - 1;

            if ((code & 64) != 0)
            {
                // Mouse wheel: button 0 scrolls up, button 1 scrolls down
                if (buffer[end] != 'M')
                {
                    return ParseResult::Ignored;
                }

                event.wheel = (code & 1) != 0 ? 1 : -1;
                event.button = 3;

                return ParseResult::Event;
            }

            event.button = code & 3;
            event.motion = (code & 32) != 0;
            event.pressed = buffer[end] == 'M';

            return ParseResult::Event;
        }

        if (buffer[2] == '[')
        {
            // Linux console F1-F5: ESC [ [ A..E
            if (buffer.size() < 4)
            {
                return ParseResult::Incomplete;
            }

            consumed = 4;

            return ParseResult::Ignored;
        }

        size_t index = 2;

        while (index < buffer.size() && buffer[index] >= 0x30 && buffer[index] <= 0x3f)
        {
            index++;
        }

        if (index >= buffer.size())
        {
            if (buffer.size() > MAX_SEQUENCE_LENGTH)
            {
                consumed = buffer.size();

                return ParseResult::Ignored;
            }

            return ParseResult::Incomplete;
        }

        consumed = index + 1;
        int parameter = std::atoi(buffer.substr(2, index - 2).c_str());
        event.type = EventType::Key;

        switch (buffer[index])
        {
            case 'A':
                event.key = TK_UP;
                break;

            case 'B':
                event.key = TK_DOWN;
                break;

            case 'C':
                event.key = TK_RIGHT;
                break;

            case 'D':
                event.key = TK_LEFT;
                break;

            case 'Z':
                event.key = TK_BACKTAB;
                break;

            case 'H':
                event.key = TK_HOME;
                break;

            case 'F':
                event.key = TK_END;
                break;

            case '~':
                if (parameter == 1 || parameter == 7)
                {
                    event.key = TK_HOME;
                }
                else if (parameter == 4 || parameter == 8)
                {
                    event.key = TK_END;
                }
                else if (parameter == 3)
                {
                    event.key = TK_DELETE;
                }
                else if (parameter == 5)
                {
                    event.key = TK_PAGE_UP;
                }
                else if (parameter == 6)
                {
                    event.key = TK_PAGE_DOWN;
                }
                else if (parameter == 19)
                {
                    event.key = TK_F8;
                }
                else if (parameter == 20)
                {
                    event.key = TK_F9;
                }
                else if (parameter == 21)
                {
                    event.key = TK_F10;
                }
                else
                {
                    return ParseResult::Ignored;
                }

                break;

            default:

                return ParseResult::Ignored;
        }

        return ParseResult::Event;
    }

    if (buffer[1] == 'O')
    {
        if (buffer.size() < 3)
        {
            return ParseResult::Incomplete;
        }

        consumed = 3;
        event.type = EventType::Key;

        switch (buffer[2])
        {
            case 'M':
                event.key = TK_ENTER;
                break;

            case 'A':
                event.key = TK_UP;
                break;

            case 'B':
                event.key = TK_DOWN;
                break;

            case 'C':
                event.key = TK_RIGHT;
                break;

            case 'D':
                event.key = TK_LEFT;
                break;

            case 'H':
                event.key = TK_HOME;
                break;

            case 'F':
                event.key = TK_END;
                break;

            default:

                return ParseResult::Ignored;
        }

        return ParseResult::Event;
    }

    // ESC followed by another key: report the Escape key alone
    consumed = 1;
    event.type = EventType::Key;
    event.key = TK_ESCAPE;

    return ParseResult::Event;
}
