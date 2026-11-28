#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h>

/*
 * v1 阻塞式（迭代式）TCP echo 服务器
 *
 * 行为：一次只服务一个连接。第一个客户端不退出，第二个客户端虽然能完成
 *      三次握手（进入已完成连接队列），但永远等不到回声。
 * 用途：这是后续 select / poll / epoll 三版要解决的"毛病现场"。
 *
 * 编译：gcc -Wall -Wextra -O2 -o 01_blocking 01_blocking.c
 * 运行：./01_blocking
 * 测试：见 README.md 的「怎么验证」
 */
int main(void)
{
    /* 客户端异常断开时，write 会收到 SIGPIPE 信号，默认动作是杀死进程；
     * 忽略它，让 write 老老实实返回 -1 并走 perror 分支。 */
    signal(SIGPIPE, SIG_IGN);

    /* 1. 创建套接字：IPv4 + TCP */
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        perror("socket");
        exit(1);
    }

    /* 2. 允许在 TIME_WAIT 期间重新 bind 同一端口，否则 Ctrl+C 后立刻重开会失败 */
    int on = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) < 0) {
        perror("setsockopt");
        exit(1);
    }

    /* 3. 填写本地地址：IPv4 + 8080 + 所有网卡 */
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(8080);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    /* 4. 把地址绑定到套接字上 */
    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        perror("bind");
        exit(1);
    }

    /* 5. 转为监听套接字，排队上限 128 */
    if (listen(listen_fd, 128) < 0) {
        perror("listen");
        exit(1);
    }
    printf("监听端口 8080，等待连接...\n");

    /* 6. 主循环：接一个连接，服务完再回到这里 */
    while (1) {
        struct sockaddr_in peer;
        socklen_t len = sizeof peer;

        int conn_fd = accept(listen_fd, (struct sockaddr *)&peer, &len);
        if (conn_fd < 0) {
            perror("accept");
            continue;               /* 出错就重新接，不退出程序 */
        }
        printf("来客人了: %s:%d\n",
               inet_ntoa(peer.sin_addr), ntohs(peer.sin_port));

        /* 7. 在这一个连接上循环收发，直到对端关闭或出错 */
        char buf[1024];
        while (1) {
            ssize_t n = read(conn_fd, buf, sizeof(buf));
            if (n < 0) {            /* 真出错 */
                perror("read");
                break;
            }
            if (n == 0) {           /* 0 = 对端关闭，不是错误 */
                printf("人走了\n");
                break;
            }
            printf("收到 %ld 字节\n", (long)n);
            if (write(conn_fd, buf, n) < 0) {   /* 第三个参数用 n，不是 sizeof buf */
                perror("write");
                break;
            }
        }

        close(conn_fd);             /* 挂断这一个连接，注意在内层循环之外 */
    }

    return 0;
}
