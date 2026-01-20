#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <cstring>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <thread>

char rootdir[256];

void func(int client){
//code for handling GETs starts here handles /,/{random},/echo/{random},/user-agent, /files/{file name}

  char buff[1024],url[1024],message[4096],action[1024];
  //buff:receives requests from recv
  //url: localhost:4221/sdf/sdd then url will cointain sdf/sdd
  //message cointains what will be returned

  recv(client,buff,sizeof(buff),0);

  for(int i=0;buff[i]!='\0';i+=1){
    if(buff[i]=='/'){
      i+=1;int j=0;
      while(buff[i]!=' '){
        url[j]=buff[i];
        i+=1;j+=1;
      }
      url[j]='\0';
      break;
    }
  }

  if(strlen(url)<1){
    strcpy(message,"HTTP/1.1 200 OK\r\n\r\n");
  }

  else{
    //if url is abc/def abc is action
    int i=0;
    for(;i<strlen(url)&&url[i]!='/';i+=1)
      action[i]=url[i];
    action[i]='\0';

    if(strcmp(action,"echo")==0){
      char len[20];
      sprintf(len,"%zu",strlen(url+5));
      strcpy(message,"HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: ");
      strcat(message,len);
      strcat(message,"\r\n\r\n");
      strcat(message,url+5);
    }

    else if(strcmp(action,"user-agent")==0){
      char data[1024];
      for(int i=0;i<strlen(buff);i+=1){
        if(buff[i]=='n'&&buff[i+1]=='t'&&buff[i+2]==':'){
          i+=4;int j=0;
          while(buff[i]!='\r'){
            data[j]=buff[i];
            i+=1;j+=1;
          }
          data[j]='\0';
        }
      }
      char len[20];
      sprintf(len,"%zu",strlen(data));
      strcpy(message,"HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: ");
      strcat(message,len);
      strcat(message,"\r\n\r\n");
      strcat(message,data);
    }
    else if(strcmp(action,"files")==0){
      char dir[256];
      if(strlen(rootdir)>0)
        strcpy(dir,rootdir);
      else  
        strcpy(dir,"");
      strcat(dir,url+6);
      FILE* fptr;
      fptr=fopen(dir,"rb");
      if(fptr==NULL){
        strcpy(message,"HTTP/1.1 404 Not Found\r\n\r\n");
      }
      else{
        char data[4096];
        int cont_len=0;
        data[0]='\0';
        cont_len=fread(data,1,sizeof(data)-1,fptr);
        data[cont_len]='\0';
        //sprintf(message,"HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Length: %d\r\n\r\n",cont_len);
        sprintf(message,"HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nContent-Length: %d\r\n\r\n",cont_len);
        strcat(message,data);
        fclose(fptr);
      }
    }
    else{
      strcpy(message,"HTTP/1.1 404 Not Found\r\n\r\n");
    }
  }
  std::cerr<<"recv: "<<buff<<std::endl;
  std::cerr<<"url: "<<url<<std::endl;
  std::cerr<<"action: "<<action<<std::endl;
  std::cerr<<"message: "<<message<<std::endl;
  send(client,message,strlen(message),0);

  close(client);
}

int main(int argc, char **argv) {
  // Flush after every std::cout / std::cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;
  
  // You can use print statements as follows for debugging, they'll be visible when running tests.
  std::cout << "Logs from your program will appear here!\n";

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) {
   std::cerr << "Failed to create server socket\n";
   return 1;
  }
  
  // Since the tester restarts your program quite often, setting SO_REUSEADDR
  // ensures that we don't run into 'Address already in use' errors
  int reuse = 1;
  if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
    std::cerr << "setsockopt failed\n";
    return 1;
  }
  
  struct sockaddr_in server_addr;
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = INADDR_ANY;
  server_addr.sin_port = htons(4221);
  
  if (bind(server_fd, (struct sockaddr *) &server_addr, sizeof(server_addr)) != 0) {
    std::cerr << "Failed to bind to port 4221\n";
    return 1;
  }
  
  int connection_backlog = 5;
  if (listen(server_fd, connection_backlog) != 0) {
    std::cerr << "listen failed\n";
    return 1;
  }
  
//client handling starts here

  for(int j=1;j<argc;j+=1){
    if(strcmp("--directory",argv[j])==0){
      if(j+1<argc)
        strcpy(rootdir,argv[j+1]);
    }
  }

  while(true){
  struct sockaddr_in client_addr;
  int client_addr_len = sizeof(client_addr);
  
  std::cout << "Waiting for a client to connect...\n";
  
  int client=accept(server_fd, (struct sockaddr *) &client_addr, (socklen_t *) &client_addr_len);
  if(client<0){
    std::cout<<"Error while connecting ro client";
    continue;
  }
  std::cout << "Client connected\n";
  std::thread(func,client).detach();
  }
  
  close(server_fd); 
  return 0;
}
