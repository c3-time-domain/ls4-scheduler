/* socket.c

   routines for opening, connecting, sending, and receiving commands
   with unix sockets
 
   DLR 2007 Mar 5
*/

#include "socket.h"

double get_ut();
extern int verbose;
extern int verbose1;

int send_command(char *command, char *reply, char *machine, 
			int port, int timeout_sec);
void init_socket_status(int s,socket_status *s_status);
int read_data(int s, char *buf, int n, int timeout_sec);
int write_data(int s, char *buf, int n);
int call_socket(char *hostname, u_short portnum, int read_timeout_sec);
int establish(u_short portnum);
int get_connection(int s);
//int wait_pipe(int pipe, int timeout_sec);

/************************************************************/

int send_command(char *command, char *reply, char *machine, int port, int timeout_sec)
{
  int i,s;
  u_short p;
  int command_pipe[2];

  for(i=0;i<MAXBUFSIZE;i++)reply[i]=0;

  if(verbose1){
     fprintf(stderr,"send_command[%d]: %12.6f command : [%s] of len %zu at [%p]\n\n",
               port,get_ut(),command,strlen(command),(void *)command);
     fflush(stderr);
  }
     

  if(strlen(command)>MAXBUFSIZE){
     fprintf(stderr,"send_command[%d]: command size too long : %s\n",
               port,command);
     return(-1);
  }

  if(verbose1){
     fprintf(stderr,
        "send_command [%d]: %12.6f calling socket with machine %s port %d\n",
         port,get_ut(),machine,port);
     fflush(stderr);
  }

  p = port;
  if ((s= call_socket(machine,p,timeout_sec)) < 0) { 
        fprintf(stderr,"send_command [%d]: could not open socket with machine %s port %d\n",
             port,machine,port);
        fflush(stderr);
        perror("send_command: call_socket");
        return(-1);
  }


  if(verbose1){
            fprintf(stderr,"send_command [%d]: %12.6f writing command : [%s] at [%p]\n\n",
		port,get_ut(),command,(void *)command);
            fflush(stderr);
  }

  //DEBUG
  if (write_data(s, (char *)command, strlen(command))
            != strlen(command)) {
  //if (write_data(s, (char *)command, strlen(command)+1)
  //        != strlen(command)+1) {
          fprintf(stderr,"send_command: can't write data to socket\n");
          return(-1);
  }
 
  if(verbose1){
          fprintf(stderr,"send_command[%d]: %12.6f reading reply with timeout %d sec \n",port,get_ut(),timeout_sec);
          fflush(stderr);
  }

  if(read_data(s,reply,MAXBUFSIZE,timeout_sec)<=0){
          fprintf(stderr,"send_command[%d]: error reading command reply\n",port);fflush(stderr);
          return(-1);
  }

  if(verbose1){
          fprintf(stderr,"send_command[%d]: %12.6f reply is %s",port,get_ut(),reply);
          fflush(stderr);
  }

  close(s);

  return(0);
}


/************************************************************/
#if 0
// not used
int wait_pipe(int pipe, int timeout_sec)
{
     struct timeval timeout;
     fd_set read_set;
     int result;

     timeout.tv_sec=timeout_sec;
     timeout.tv_usec=0;

     /* add pipe to the read_set */
     FD_ZERO(&read_set);
     FD_SET(pipe,&read_set);

     /* wait for data on the pipe */
     result=select(pipe+1,&read_set,NULL,NULL,&timeout);
     if(result==0){
       fprintf(stderr,"wait_pipe: timeout waiting for command on command pipe\n");
       fflush(stderr);
       return(-1);
     }
     else if (result==-1){
       fprintf(stderr,"wait_pipe: error waiting for command on command pipe\n");
       fflush(stdout);
       return(-1);
     }
    
     return(0);
}
#endif
/************************************************************/


void init_socket_status(int s,socket_status *s_status)
{
	s_status->max_fd=s+1;

	/* initialize s_status so that select command waits for socket to
	   become readable */
 
	FD_SET(s,&(s_status->readfds));

	/* clear the write and exception lists */

	FD_ZERO(&(s_status->writefds));
	FD_ZERO(&(s_status->exceptfds));

	/* set wait timeout to zero so that select command will return
	   immediately if the socket is not readyu to be written to */

	(s_status->timeout).tv_sec=0;
	(s_status->timeout).tv_usec=0;

	return;
}

/************************************************************/

#include <errno.h>
#include <sys/select.h>

int read_data(int s, char *buf, int n, int timeout_sec)
{
    int bcount = 0, br;
    char *buf_ptr = buf;
    struct timeval t_start, t_now, tv;
    fd_set readfds;
    long elapsed;

    if (timeout_sec <= 0) {
        fprintf(stderr,"timeout [%d] <= 0\n",timeout_sec); fflush(stderr);
        return(-1);
    }

    if (verbose1) {
        fprintf(stderr,"read_data: reading up to %d bytes with timeout %d sec\n",n,timeout_sec);
        fflush(stderr);
    }

    gettimeofday(&t_start, NULL);

    while (bcount < n) {
        /* compute remaining time */
        gettimeofday(&t_now, NULL);
        elapsed = t_now.tv_sec - t_start.tv_sec;
        if (elapsed >= timeout_sec) {
            fprintf(stderr,"read_data: ERROR timeout reading %d bytes, only %d read\n",n,bcount);
            fflush(stderr);
            return(-1);
        }
        tv.tv_sec  = timeout_sec - elapsed;
        tv.tv_usec = 0;

        FD_ZERO(&readfds);
        FD_SET(s, &readfds);

        int sel = select(s + 1, &readfds, NULL, NULL, &tv);
        if (sel < 0) {
            if (errno == EINTR) continue;
            fprintf(stderr,"read_data: ERROR select error\n"); fflush(stderr);
            perror("read_data: select");
            return(-1);
        }
        if (sel == 0) {
            fprintf(stderr,"read_data: ERROR timeout reading %d bytes, only %d read\n",n,bcount);
            fflush(stderr);
            return(-1);
        }

        br = read(s, buf_ptr, n - bcount);
        if (br > 0) {
            bcount += br;
            buf_ptr += br;
            /* original code treats embedded NUL or zero-byte read as end-of-message */
            if (br == 0 || *(buf_ptr - 1) == 0 || (bcount > 0 && buf[bcount-1] == 0)) {
                if (verbose1) {
                    fprintf(stderr,"read_data: done reading socket with %d/%d bytes read\n",bcount,n);
                    fprintf(stderr,"read_data: buffer is [%s]\n",buf);
                    fflush(stderr);
                }
                return(bcount);
            }
        } else if (br == 0) {
            /* peer closed connection */
            if (verbose1) {
                fprintf(stderr,"read_data: peer closed, %d/%d bytes read\n",bcount,n);
                fflush(stderr);
            }
            return(bcount);
        } else {
            /* br < 0 */
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
                /* spurious wakeup, loop and select again */
                continue;
            }
            fprintf(stderr,"read_data: ERROR read error\n"); fflush(stderr);
            perror("read_data: ERROR read error");
            return(-1);
        }
    }

    return(bcount);
}

/************************************************************/
int write_data(int s,         /* connected socket */
	       char *buf,     /* pointer to the buffer */
	       int n)         /* number of characters (bytes) we want */
{ 
    int bcount, /* counts bytes read */
    br; /* bytes read this pass */
    char *buf_ptr;

    /* don't want to alter buf, just buf_ptr */
    buf_ptr =  buf;
    bcount= 0;
    br= 0;
    while (bcount < n) { /* loop until full buffer */
 	if ((br= write(s,buf_ptr,n-bcount)) > 0) {
 	    bcount += br; /* increment byte counter */
 	    buf_ptr += br; /* move buffer ptr for next read */
 	}
 	if (br < 0) /* signal an error to the caller */
 	    return(-1);
    }
    
    return(bcount);
 }


/************************************************************/
 
int call_socket(char *hostname, u_short portnum, int read_timeout_sec)
 { 
     struct sockaddr_in sa;
     struct hostent *hp;
     int s;
     int flags;
     int connect_result;
     int so_error;
     socklen_t so_error_len;
     fd_set write_set;
     struct timeval connect_timeout;

     if ((hp= gethostbyname(hostname)) == NULL) { /* do we know the host's */
 	errno= ECONNREFUSED; /* address? */
 	return(-1); /* no */
     }

     bzero(&sa,sizeof(sa));
     bcopy(hp->h_addr,(char *)&sa.sin_addr,hp->h_length); /* set address */
     sa.sin_family= hp->h_addrtype;
     sa.sin_port= htons((u_short)portnum);
     if ((s= socket(hp->h_addrtype,SOCK_STREAM,0)) < 0) /* get socket */
 	return(-1);

     struct timeval tv;
     tv.tv_sec = read_timeout_sec;  
     tv.tv_usec = 0;
     setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);

     flags = fcntl(s, F_GETFL, 0);
     if (flags < 0) {
        close(s);
        return(-1);
     }

     if (fcntl(s, F_SETFL, flags | O_NONBLOCK) < 0) {
        close(s);
        return(-1);
     }

     connect_result = connect(s,(const struct sockaddr* )&sa,sizeof sa);
     if (connect_result < 0) {
        if (errno != EINPROGRESS) {
           close(s);
           return(-1);
        }

        FD_ZERO(&write_set);
        FD_SET(s, &write_set);
        connect_timeout.tv_sec = read_timeout_sec;
        connect_timeout.tv_usec = 0;

        connect_result = select(s + 1, NULL, &write_set, NULL, &connect_timeout);
        if (connect_result <= 0) {
           if (connect_result == 0) {
              errno = ETIMEDOUT;
           }
           close(s);
           return(-1);
        }

        so_error = 0;
        so_error_len = sizeof(so_error);
        if (getsockopt(s, SOL_SOCKET, SO_ERROR, &so_error, &so_error_len) < 0) {
           close(s);
           return(-1);
        }
        if (so_error != 0) {
           errno = so_error;
           close(s);
           return(-1);
        }
     }

     if (fcntl(s, F_SETFL, flags) < 0) {
        close(s);
        return(-1);
     }
     
     return(s);
 }
/************************************************************/

int get_connection(int s)  /* connect to socket created with establish() */
{ 
    struct sockaddr_in isa; /* address of socket */
    int i; /* size of address */
    int t; /* socket of connection */

    i = sizeof(isa); /* find socket's address */
    
    getsockname(s,(struct sockaddr* )&isa,&i); /* for accept() */

    if ((t = accept(s,(struct sockaddr* )&isa,&i)) < 0) /* accept connection if there is one */
 	return(-1);
 	
    return(t);
}
 
/************************************************************/
int establish(u_short portnum)
{ 
    char myname[MAXHOSTNAME+1];
    int s;
    struct sockaddr_in sa;
    struct hostent *hp;

    bzero(&sa,sizeof(struct sockaddr_in)); /* clear our address */
    
    gethostname(myname,MAXHOSTNAME); /* who are we? */
    
    
    hp= gethostbyname(myname); /* get our address info */
    
    if (hp == NULL) /* we don't exist !? */
 	return(-1);
 	
    sa.sin_family= hp->h_addrtype; /* this is our host address */
    sa.sin_port= htons(portnum); /* this is our port number */
    
 
    if ((s= socket(AF_INET,SOCK_STREAM,0)) < 0){/* create socket */
       fprintf(stderr,"establish: can't open socket\n");
 	return(-1);
    }
    
    
    if (bind(s,(const  struct sockaddr* )&sa,sizeof(sa)) < 0) {
        fprintf(stderr,"establish: can't bind socket\n");
	close(s);
	return(-1); /* bind address to socket */
    }
    
    listen(s, 3); /* max # of queued connects */
    
    return(s);
 }
