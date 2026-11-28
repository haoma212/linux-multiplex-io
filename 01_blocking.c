#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<unistd.h>
#include<sys/types.h>
#include<sys/stat.h>
#include<sys/fcntl.h>
#include<pthread.h>
#include<signal.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<sys/socket.h>
#include<errno.h>


int main(void)
{
	signal(SIGPIPE, SIG_IGN);
    int listen_fd = socket(AF_INET,SOCK_STREAM,0);
	if(listen_fd <0)
	{  
		perror("socket");
	    exit(1);
	}
    int on = 1;
	setsockopt(listen_fd,SOL_SOCKET,SO_REUSEADDR,&on,sizeof(on));
    struct sockaddr_in addr;
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(8080);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	if(bind(listen_fd,(struct sockaddr*)&addr,sizeof addr)<0)
	{
		perror("bind");
		exit(1);
	}
    if(listen(listen_fd,128)<0)
	{
		perror("listen");
		exit(1);
	}
	printf("端口号8080,等待\n");
	while(1)
	{
		struct sockaddr_in peer;
        socklen_t len =sizeof peer;

		int conn_fd = accept(listen_fd ,(struct sockaddr*)&peer,&len);
		if(conn_fd <0)
		{
           perror("accept");
		   continue;
		}
		printf("来客人里:%s:%d\n",
				inet_ntoa(peer.sin_addr),ntohs(peer.sin_port));

		char buf[1024];
		while(1)
		{
			ssize_t n =read(conn_fd,buf,sizeof(buf));
			if(n<0)
			{
				perror("read");
				break;
			}
			if(n ==0)
			{
				printf("人走啦\n");
				break;
			}
			printf("收到%ld字节诶\n",(long)n);
			if(write(conn_fd ,buf,n)<0)
			{
				perror("write");
				break;
			}
		}
		close(conn_fd);
	}
	return 0;
}
