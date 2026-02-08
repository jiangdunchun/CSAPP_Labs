#include <stdio.h>
#include "csapp.h"

#define LOG_INFO(fmt, ...) printf(fmt, ##__VA_ARGS__)

/* Recommended max cache and object sizes */
#define MAX_CACHE_SIZE 1049000
#define MAX_OBJECT_SIZE 102400

/* You won't lose style points for including this long line in your code */
static const char *user_agent_hdr = "User-Agent: Mozilla/5.0 (X11; Linux x86_64; rv:10.0.3) Gecko/20120305 Firefox/10.0.3\r\n";

void echo(int connfd);
void *thread(void *vargp);
char *hit_cache(char *url, size_t *obj_size);
void push_cache(char *url, char *obj, size_t obj_size);

int main(int argc,char **argv)
{
    int listenfd, *connfdp;
    socklen_t clientlen;
    struct sockaddr_storage clientaddr;
    pthread_t tid;
    if (argc != 2) {
        fprintf(stderr,"usage: %s <port>\n", argv[0]);
        exit(0);
    }
    listenfd = Open_listenfd(argv[1]);

    while(1){
        clientlen = sizeof(struct sockaddr_storage);
        connfdp = Malloc(sizeof(int));
        *connfdp = Accept(listenfd, (SA *) &clientaddr, &clientlen);
        Pthread_create(&tid, NULL, thread, connfdp);
    }
}

/* Thread routine */
void *thread(void *vargp)
{
    int connfd = *((int *)vargp);
    Pthread_detach(pthread_self());
    Free(vargp);
    echo(connfd);
    Close(connfd);
    return NULL;
}

void echo(int connfd) {
    size_t n;
    char buf[MAXLINE];
    char url[MAXLINE], host[MAXLINE], other_content[MAXLINE];
    char *path = NULL, *port = "80";
    rio_t rio;

    LOG_INFO("****receive from client****\n");
    Rio_readinitb(&rio, connfd);
    while((n = Rio_readlineb(&rio, buf, MAXLINE)) != 0) {
        if (strcmp(buf, "\r\n") == 0) break;

        while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) {
            buf[n-1] = '\0';
            n--;
        }
        LOG_INFO("%s\n", buf);

        static char *HOST_KEY = "Host: ";
        static char *USER_AGENT_KEY = "User-Agent: ";
        static char *CONNECTION_KEY = "Connection: ";
        static char *PROXY_CONNECTION_KEY = "Proxy-Connection: ";
        if (sscanf(buf, "GET http://%s %*s", url) > 0) {
            char *url_split = strchr(url, '/');
            int host_len = url_split ? (url_split - url) : strlen(url);
            memcpy(host, url, host_len);
            char *port_split = strchr(host, ':');
            if (port_split) {
                port = port_split + 1;
                (*port_split) = '\0';
            }
            path = url + host_len;

            // LOG_INFO("host: %s, port: %s, path: %s\n", host, port, path);
        }
        else if (strncmp(buf, HOST_KEY, strlen(HOST_KEY)) == 0 
            || strncmp(buf, USER_AGENT_KEY, strlen(USER_AGENT_KEY)) == 0 
            || strncmp(buf, CONNECTION_KEY, strlen(CONNECTION_KEY)) == 0
            || strncmp(buf, PROXY_CONNECTION_KEY, strlen(PROXY_CONNECTION_KEY)) == 0 ) {
            continue;
        }
        else {
            sprintf(other_content, "%s\r\n", buf);
        }

        // printf("server received %d bytes\n",(int)n);
        // Rio_writen(connfd, buf, n);
    }
    LOG_INFO("\r\n");

    size_t cache_obj_size = 0;
    char *cache_obj = hit_cache(url, &cache_obj_size);
    if (cache_obj) {
        Rio_writen(connfd, cache_obj, cache_obj_size);
        return;
    }

    char req_content[MAXLINE];
    sprintf(req_content, "GET %s HTTP/1.0\r\nHost: %s:%s\r\nUser-Agent: %sConnection: close\r\nProxy-Connection: close\r\n%s\r\n",
    path, host, port, user_agent_hdr, other_content);
    LOG_INFO("****send to server****\n%s", req_content);
    int serverfd = Open_clientfd(host, port);
    Rio_writen(serverfd, req_content, strlen(req_content));

    LOG_INFO("****send to client****\n");
    rio_t server_rio;
    Rio_readinitb(&server_rio, serverfd);
    cache_obj_size = 0;
    char cache_obj_[MAX_OBJECT_SIZE];
    char res_content[MAXLINE];
    LOG_INFO("header=>\n");
    while ((n = Rio_readlineb(&server_rio, res_content, MAXLINE)) != 0) {
        LOG_INFO("%s", res_content);
        if (cache_obj_size + n < MAX_CACHE_SIZE) {
            memcpy(cache_obj_ + cache_obj_size, res_content, n);
        }
        cache_obj_size += n;
        Rio_writen(connfd, res_content, n);
        if (strcmp(res_content, "\r\n") == 0) break;
    }
    LOG_INFO("content=>\n");
    while ((n = Rio_readnb(&server_rio, res_content, MAXLINE)) > 0) {
        LOG_INFO("%i bytes\n", n);
        if (cache_obj_size + n < MAX_CACHE_SIZE) {
            memcpy(cache_obj_ + cache_obj_size, res_content, n);
        }
        cache_obj_size += n;
        Rio_writen(connfd, res_content, n);
    }

    if (cache_obj_size <= MAX_OBJECT_SIZE) {
        push_cache(url, cache_obj_, cache_obj_size);
    }
}

size_t cache_size = 0;
struct block {
    char *buffer;
    size_t buffer_size;
    char *url;

    struct block *prev, *next;
};
struct block *head = NULL;

char *hit_cache(char *url, size_t *obj_size) {
    *obj_size = 0;
    struct block *now_block = head;
    while (now_block) {
        if (strcmp(now_block->url, url) == 0) {
            *obj_size = now_block->buffer_size;
            LOG_INFO(">>>>>cache hit(%s %i)\n", url, *obj_size);
            return now_block->buffer; 
        }
        now_block = now_block->next;
    }

    LOG_INFO(">>>>>cache miss(%s)\n", url);
    return NULL;
}

void push_cache(char *url, char *obj, size_t obj_size) {
    LOG_INFO(">>>>>cache add(%s %i)\n", url, obj_size);
    struct block *blk = (struct block*)malloc(sizeof(struct block));
    blk->buffer = (char *)malloc(obj_size);
    memcpy(blk->buffer, obj, obj_size);
    blk->buffer_size = obj_size;
    blk->url = (char *)malloc(strlen(url) + 1);
    memcpy(blk->url, url, strlen(url));
    blk->prev = NULL;
    blk->next = head;
    if (head) head->prev = blk;
    head = blk;

    cache_size += obj_size;
    if (cache_size > MAX_CACHE_SIZE) {
        struct block *end = head;
        while (end->next) end = end->next;
        while (cache_size > MAX_CACHE_SIZE) {
            struct block *now = end;
            end = now->prev;
            end->next = NULL;

            cache_size -= now->buffer_size;
            LOG_INFO(">>>>>cache evict(%s %i)\n", now->url, now->buffer_size);
            free(now->buffer);
            free(now->url);
            free(now);
        }
    }
}
