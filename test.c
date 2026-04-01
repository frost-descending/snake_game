#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <time.h>
#include <string.h>
#include <signal.h>

#define WIDTH 40
#define HEIGHT 20
#define MAXLEN (WIDTH * HEIGHT)

typedef struct
{
    int x, y;
} Point;

static struct termios orig_termios;
int game_over = 0;

void disable_raw_mode()
{
    tcsetattr(STDIN_FILENO, TCSANOW, &orig_termios);
}

void enable_raw_mode()
{
    //读取终端（TTY）设备当前的属性设置，并将其保存在orig_termios结构中，保存原始终端状态 , 以便稍后恢复
    tcgetattr(STDIN_FILENO, &orig_termios);

    //程序退出时，通过atexit调用disable_raw_mode 在调用
    //tcsetattr恢复原始终端状态，避免终端卡在 raw 模式
    atexit(disable_raw_mode);
    struct termios raw = orig_termios;
    //本地模式标志，ECHO表示输入的字符会被回显，ICANON表示启用规范模式
    //在这种模式下输入会被行缓冲，直到用户按下回车键才会被处理。
    //通过使用位操作符&=和~，我们将这些标志位清除，
    //从而禁用回显和规范模式，使得输入可以立即被处理。
    raw.c_lflag &= ~(ECHO | ICANON);
    //控制字符数组，VMIN和VTIME分别用于设置非规范模式下的最小输入字节数和超时时间
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    //将修改后的终端属性立即应用到标准输入，使其进入“raw 模式”。
    //TCSANOW：立即应用更改（无延迟）
    tcsetattr(STDIN_FILENO, TCSANOW, &raw);
}

int kbhit()
{
    char c;
    int n = read(STDIN_FILENO, &c, 1);
    if (n == 1)
    {
        ungetc(c, stdin);
        return 1;
    }
    return 0;
}

int getch_nonblock()
{
    char c;
    int n = read(STDIN_FILENO, &c, 1);
    if (n == 1)
        return (unsigned char)c;
    return -1;
}

Point snake[MAXLEN];
int snake_len;
Point food;
int dir_x = 1, dir_y = 0;
int score = 0;
int speed_ms = 180;
int paused = 0;

void place_food()
{
    srand((unsigned)time(NULL) ^ (unsigned)getpid());
    while (1)
    {
        int fx = rand() % (WIDTH - 2) + 1;
        int fy = rand() % (HEIGHT - 2) + 1;
        int ok = 1;
        for (int i = 0; i < snake_len; i++)
        {
            if (snake[i].x == fx && snake[i].y == fy)
            {
                ok = 0;
                break;
            }
        }
        if (ok)
        {
            food.x = fx;
            food.y = fy;
            break;
        }
    }
}

void init_game()
{
    snake_len = 5;
    int midx = WIDTH / 2;
    int midy = HEIGHT / 2;
    for (int i = 0; i < snake_len; i++)
    {
        snake[i].x = midx - i;
        snake[i].y = midy;
    }
    dir_x = 1;
    dir_y = 0;
    score = 0;
    speed_ms = 180;
    paused = 0;
    place_food();
}

void draw()
{
    printf("\x1b[2J\x1b[H");
    for (int y = 0; y < HEIGHT; y++)
    {
        for (int x = 0; x < WIDTH; x++)
        {
            if (x == 0 || x == WIDTH - 1 || y == 0 || y == HEIGHT - 1)
            {
                putchar('#');
            }
            else if (x == food.x && y == food.y)
            {
                putchar('*');
            }
            else
            {
                int printed = 0;
                for (int i = 0; i < snake_len; i++)
                {
                    if (snake[i].x == x && snake[i].y == y)
                    {
                        putchar(i == 0 ? 'O' : 'o');
                        printed = 1;
                        break;
                    }
                }
                if (!printed)
                    putchar(' ');
            }
        }
        putchar('\n');
    }
    printf("Score: %d  Length: %d  Speed: %dms  (P=暂停  +/- 调速  Q=退出)\n", score, snake_len, speed_ms);
    if (paused)
    {
        printf("[暂停中] 按 P 继续\n");
    }
    fflush(stdout);
}

int collides_with_snake(int x, int y)
{
    for (int i = 0; i < snake_len; i++)
    {
        if (snake[i].x == x && snake[i].y == y)
            return 1;
    }
    return 0;
}

void update()
{
    if (paused)
        return;
    Point head = snake[0];
    Point next = {head.x + dir_x, head.y + dir_y};
    if (next.x <= 0 || next.x >= WIDTH - 1 || next.y <= 0 || next.y >= HEIGHT - 1)
    {
        game_over = 1;
        return;
    }
    if (collides_with_snake(next.x, next.y))
    {
        game_over = 1;
        return;
    }
    if (next.x == food.x && next.y == food.y)
    {
        score += 10;
        if (speed_ms > 40)
            speed_ms -= 5;
        for (int i = snake_len; i > 0; i--)
            snake[i] = snake[i - 1];
        snake[0] = next;
        snake_len++;
        if (snake_len > MAXLEN - 2)
            snake_len = MAXLEN - 2;
        place_food();
    }
    else
    {
        for (int i = snake_len - 1; i > 0; i--)
            snake[i] = snake[i - 1];
        snake[0] = next;
    }
}

void handle_input()
{
    int c;
    while ((c = getch_nonblock()) != -1)
    {
        if (c == 3 || c == 'q' || c == 'Q')
        {
            game_over = 1;
            return;
        }
        if (c == 'p' || c == 'P')
        {
            paused = !paused;
            return;
        }
        if (c == '+' || c == '=')
        {
            if (speed_ms > 20)
                speed_ms -= 10;
            return;
        }
        if (c == '-')
        {
            if (speed_ms < 500)
                speed_ms += 10;
            return;
        }
        if (c == 27)
        {
            int c1 = getch_nonblock();
            int c2 = getch_nonblock();
            if (c1 == '[')
            {
                if (c2 == 'A' && dir_y != 1)
                {
                    dir_x = 0;
                    dir_y = -1;
                }
                if (c2 == 'B' && dir_y != -1)
                {
                    dir_x = 0;
                    dir_y = 1;
                }
                if (c2 == 'C' && dir_x != -1)
                {
                    dir_x = 1;
                    dir_y = 0;
                }
                if (c2 == 'D' && dir_x != 1)
                {
                    dir_x = -1;
                    dir_y = 0;
                }
            }
        }
        if (c == 'w' || c == 'W')
        {
            if (dir_y != 1)
            {
                dir_x = 0;
                dir_y = -1;
            }
        }
        if (c == 's' || c == 'S')
        {
            if (dir_y != -1)
            {
                dir_x = 0;
                dir_y = 1;
            }
        }
        if (c == 'a' || c == 'A')
        {
            if (dir_x != 1)
            {
                dir_x = -1;
                dir_y = 0;
            }
        }
        if (c == 'd' || c == 'D')
        {
            if (dir_x != -1)
            {
                dir_x = 1;
                dir_y = 0;
            }
        }
    }
}

void sigint_handler(int signo)
{
    (void)signo;
    game_over = 1;
}

int main()
{
    signal(SIGINT, sigint_handler);
    enable_raw_mode();
    init_game();
    while (!game_over)
    {
        handle_input();
        update();
        draw();
        if (game_over)
            break;
        struct timespec ts = {.tv_sec = speed_ms / 1000, .tv_nsec = (speed_ms % 1000) * 1000000};
        nanosleep(&ts, NULL);
    }
    disable_raw_mode();
    printf("\n游戏结束。最终得分: %d,长度: %d\n", score, snake_len);
    return 0;
}
