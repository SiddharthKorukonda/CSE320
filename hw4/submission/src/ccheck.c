#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>

#include "ccheck.h"
#include "debug.h"

/*
 * Options (see the assignment document for details):
 *   -w           play white
 *   -b           play black
 *   -r           randomized play
 *   -v           give info about search
 *   -d           don't try to use X window system display
 *   -t           tournament mode
 *   -a <num>     set average time per move (in seconds)
 *   -i <file>    initialize from saved game score
 *   -o <file>    specify transcript file name
 */

extern int randomized;
extern int depth;
extern int avgtime;
extern int verbose;

int tournamentMode=0;
int textDisplay=0;
int whiteEngine=0;
int blackEngine=0;
int moveCounter=0;

char *savedGame=NULL;

FILE *transcriptFile=NULL;
FILE *toDisplay=NULL;
FILE *fromDisplay=NULL;
FILE *toEngine=NULL;
FILE *fromEngine=NULL;

pid_t displayPid=-1;
pid_t enginePid=-1;

volatile sig_atomic_t terminateRequested=0;
volatile sig_atomic_t childExited=0;

void signalHandling(int signal) {
    if(signal==SIGCHLD) {
        childExited=1;
    } else {
        terminateRequested=1;
    }
}

void setupSignal(int signum) {
    struct sigaction sa;
    sa.sa_handler=signalHandling;
    sa.sa_flags=0;
    sigemptyset(&sa.sa_mask);
    sigaction(signum,&sa,NULL);
}

void gracefulShutdown(int exitStatus) {
    if(transcriptFile!=NULL) {
        fclose(transcriptFile);
    }
    
    if(toDisplay!=NULL) {
        fclose(toDisplay);
    }
    
    if(fromDisplay!=NULL) {
        fclose(fromDisplay);
    }
    
    if(displayPid>0) {
        kill(displayPid,SIGTERM);
        waitpid(displayPid,NULL,0);
    }
    
    if(toEngine!=NULL) {
        fclose(toEngine);
    }
    
    if(fromEngine!=NULL) {
        fclose(fromEngine);
    }
    
    if(enginePid>0) {
        kill(enginePid,SIGTERM);
        waitpid(enginePid,NULL,0);
    }
    
    exit(exitStatus);
}

int validargs(int mode,void *data,void *board,void *result) {
    if(mode==0) {
        int character=*(int*)data;
        int output=0;
        
        switch(character) {
            case ' ':
            case '\t':
            case '\n':
            case '\r':
            case '\v':
            case '\f':
                output=1;
                break;
        }
        
        return output;
    } else if(mode==1) {
        Player current=*(Player*)data;
        
        if(current==X) {
            return whiteEngine;
        } else if(current==O) {
            return blackEngine;
        }
        return 0;
    } else if(mode==2) {
        char *text=(char*)data;
        Board *position=(Board*)board;
        Move *output=(Move*)result;
        
        char cleaned[256];
        size_t index=0;
        size_t textLength=strlen(text);
        
        for(size_t i=0;i<textLength&&index<255;i++) {
            char current=text[i];
            
            if(current=='\r'||current=='\n') {
                continue;
            }
            
            unsigned char temp=current;
            int tempInt=(int)temp;
            if(validargs(0,&tempInt,NULL,NULL)) {
                continue;
            }
            
            cleaned[index++]=current;
        }
        
        cleaned[index]='\0';
        
        if(index==0) {
            return 0;
        }
        
        Player who=player_to_move(position);
        const char *prefix;
        if(who==X) {
            prefix="white:";
        } else {
            prefix="black:";
        }
        
        char combined[320];
        size_t prefixLength=strlen(prefix);
        
        memcpy(combined,prefix,prefixLength);
        memcpy(combined+prefixLength,cleaned,index);
        combined[prefixLength+index]='\0';
        
        int pipeList[2];
        if(pipe(pipeList)<0) {
            return -1;
        }
        
        pid_t childPid=fork();
        if(childPid<0) {
            close(pipeList[0]);
            close(pipeList[1]);
            return -1;
        }
        
        if(childPid==0) {
            dup2(pipeList[1],STDOUT_FILENO);
            close(pipeList[0]);
            close(pipeList[1]);
            
            fputs(combined,stdout);
            fputc('\n',stdout);
            fflush(stdout);
            
            _exit(EXIT_SUCCESS);
        }
        
        close(pipeList[1]);
        FILE *stream=fdopen(pipeList[0],"r");
        Move parsed=read_move_from_pipe(stream,position);
        fclose(stream);
        
        int status=0;
        waitpid(childPid,&status,0);
        
        if(parsed==0) {
            return -1;
        }
        
        *output=parsed;
        return 1;
    }
    
    return 0;
}

void displayBoard(Board *position) {
    if(textDisplay) {
        print_bd(position,stdout);
        fflush(stdout);
    }
}

Move boardInteractive(int mode,Board *position,Board *oldPosition,Move action) {
    if(mode==0) {
        if(!textDisplay&&toDisplay!=NULL&&displayPid>0) {
            fputc('>',toDisplay);
            print_move(oldPosition,action,toDisplay);
            fputc('\n',toDisplay);
            fflush(toDisplay);
            kill(displayPid,SIGHUP);
            
            if(fromDisplay!=NULL) {
                char buffer[256];
                fgets(buffer,sizeof(buffer),fromDisplay);
            }
        }
        return 0;
    } else if(mode==1) {
        if(textDisplay||toDisplay==NULL||fromDisplay==NULL||displayPid<=0) {
            return 0;
        }
        
        fputc('<',toDisplay);
        fputc('\n',toDisplay);
        fflush(toDisplay);
        kill(displayPid,SIGHUP);
        
        return read_move_from_pipe(fromDisplay,position);
    }
    
    return 0;
}

void recordMove(Board *position,Move action) {
    if(transcriptFile==NULL) {
        moveCounter++;
        return;
    }
    
    int number=(moveCounter/2)+1;
    fprintf(transcriptFile,"%d. ",number);
    
    if(moveCounter%2==1) {
        fputs("... ",transcriptFile);
    }
    
    print_move(position,action,transcriptFile);
    fputc('\n',transcriptFile);
    fflush(transcriptFile);
    
    moveCounter++;
}

void history(Board *position) {
    if(savedGame==NULL) {
        return;
    }
    
    FILE *input=fopen(savedGame,"r");
    if(input==NULL) {
        return;
    }
    
    char line[512];
    Board *snapshot=newbd();
    
    for(int i=0;i<10000;i++) {
        char *check=fgets(line,sizeof(line),input);
        if(check==NULL) {
            break;
        }
        
        copybd(position,snapshot);
        
        Move action=0;
        int status=validargs(2,(void*)line,(void*)position,(void*)&action);
        
        if(status<0) {
            fclose(input);
            abort();
        }
        
        if(status==0) {
            continue;
        }
        
        recordMove(position,action);
        boardInteractive(0,NULL,snapshot,action);
        
        if(toEngine!=NULL&&enginePid>0) {
            fputc('>',toEngine);
            print_move(snapshot,action,toEngine);
            fputc('\n',toEngine);
            fflush(toEngine);
            kill(enginePid,SIGHUP);
            
            if(fromEngine!=NULL) {
                char response[256];
                fgets(response,sizeof(response),fromEngine);
            }
        }
        
        apply(position,action);
    }
    
    fclose(input);
}

int engineComms(int mode,Board *position,Board *oldPosition,Move action,Move *output) {
    if(mode==0) {
        if(!whiteEngine&&!blackEngine) {
            return 1;
        }
        
        int inputPipe[2];
        int outputPipe[2];
        
        if(pipe(inputPipe)<0) {
            return 0;
        }
        
        if(pipe(outputPipe)<0) {
            close(inputPipe[0]);
            close(inputPipe[1]);
            return 0;
        }
        
        pid_t childPid=fork();
        enginePid=childPid;
        
        if(childPid<0) {
            close(inputPipe[0]);
            close(inputPipe[1]);
            close(outputPipe[0]);
            close(outputPipe[1]);
            return 0;
        }
        
        if(childPid==0) {
            dup2(inputPipe[0],STDIN_FILENO);
            dup2(outputPipe[1],STDOUT_FILENO);
            
            close(inputPipe[0]);
            close(inputPipe[1]);
            close(outputPipe[0]);
            close(outputPipe[1]);
            
            engine(position);
            
            _exit(EXIT_SUCCESS);
        }
        
        close(inputPipe[0]);
        close(outputPipe[1]);
        
        toEngine=fdopen(inputPipe[1],"w");
        fromEngine=fdopen(outputPipe[0],"r");
        
        setvbuf(toEngine,NULL,_IOLBF,0);
        setvbuf(fromEngine,NULL,_IOLBF,0);
        
        char greeting[256];
        fgets(greeting,sizeof(greeting),fromEngine);
        
        return 1;
    } else if(mode==1) {
        fputc('<',toEngine);
        fputc('\n',toEngine);
        fflush(toEngine);
        kill(enginePid,SIGHUP);
        
        Move answer=read_move_from_pipe(fromEngine,position);
        *output=answer;
        return 1;
    } else if(mode==2) {
        fputc('>',toEngine);
        print_move(oldPosition,action,toEngine);
        fputc('\n',toEngine);
        fflush(toEngine);
        kill(enginePid,SIGHUP);
        
        char buffer[256];
        fgets(buffer,sizeof(buffer),fromEngine);
        
        return 1;
    }
    
    return 0;
}

int ccheck(int argc,char *argv[]) {
    int option=0;
    opterr=0;
    
    for(int i=0;i<1000;i++) {
        option=getopt(argc,argv,"dwbrvta:i:o:");
        if(option==-1) {
            break;
        }
        
        switch(option) {
            case 'd':
                textDisplay=1;
                break;
            case 'w':
                whiteEngine=1;
                break;
            case 'b':
                blackEngine=1;
                break;
            case 'r':
                randomized=1;
                break;
            case 'v':
                verbose=1;
                break;
            case 't':
                tournamentMode=1;
                break;
            case 'a': {
                char *endPointer=NULL;
                long value=strtol(optarg,&endPointer,10);
                
                if(endPointer==optarg||*endPointer!='\0'||value<0) {
                    fprintf(stderr,"usage: ccheck [-d] [-w] [-b] [-r] [-v] [-t] [-a N] [-i file] [-o file]\n");
                    return EXIT_FAILURE;
                }
                
                avgtime=(int)value;
                break;
            }
            case 'i':
                savedGame=optarg;
                break;
            case 'o':
                transcriptFile=fopen(optarg,"w");
                break;
            default:
                fprintf(stderr,"usage: ccheck [-d] [-w] [-b] [-r] [-v] [-t] [-a N] [-i file] [-o file]\n");
                return EXIT_FAILURE;
        }
    }
    
    if(depth<1) {
        depth=1;
    }
    
    setupSignal(SIGINT);
    setupSignal(SIGHUP);
    setupSignal(SIGPIPE);
    setupSignal(SIGTERM);
    setupSignal(SIGCHLD);
    
    Board *currentBoard=newbd();
    Board *previousBoard=newbd();
    
    if(textDisplay==0) {
        int childInput[2];
        int childOutput[2];
        
        int pipe1=pipe(childInput);
        int pipe2=pipe(childOutput);
        
        int pipeFailed=0;
        if(pipe1<0) {
            pipeFailed=1;
        }
        if(pipe2<0) {
            pipeFailed=1;
        }
        
        if(pipeFailed) {
            printf("Using ASCII display.\n");
            textDisplay=1;
        } else {
            pid_t childPid=fork();
            displayPid=childPid;
            
            if(childPid<0) {
                close(childInput[0]);
                close(childInput[1]);
                close(childOutput[0]);
                close(childOutput[1]);
                textDisplay=1;
                printf("Using ASCII display.\n");
            } else if(childPid==0) {
                dup2(childInput[0],STDIN_FILENO);
                dup2(childOutput[1],STDOUT_FILENO);
                
                close(childInput[0]);
                close(childInput[1]);
                close(childOutput[0]);
                close(childOutput[1]);
                
                execl("util/xdisp","xdisp",(char*)NULL);
                
                _exit(127);
            } else {
                close(childInput[0]);
                close(childOutput[1]);
                
                toDisplay=fdopen(childInput[1],"w");
                fromDisplay=fdopen(childOutput[0],"r");
                
                int streamValid=1;
                if(toDisplay==NULL) {
                    streamValid=0;
                }
                if(fromDisplay==NULL) {
                    streamValid=0;
                }
                
                if(streamValid) {
                    setvbuf(toDisplay,NULL,_IOLBF,0);
                    setvbuf(fromDisplay,NULL,_IOLBF,0);
                    
                    char greeting[256];
                    if(fgets(greeting,sizeof(greeting),fromDisplay)!=NULL) {
                        printf("Using X Window System display.\n");
                    } else {
                        fclose(toDisplay);
                        fclose(fromDisplay);
                        toDisplay=NULL;
                        fromDisplay=NULL;
                        kill(displayPid,SIGTERM);
                        waitpid(displayPid,NULL,0);
                        displayPid=-1;
                        textDisplay=1;
                        printf("Using ASCII display.\n");
                    }
                } else {
                    if(toDisplay!=NULL) {
                        fclose(toDisplay);
                    }
                    if(fromDisplay!=NULL) {
                        fclose(fromDisplay);
                    }
                    toDisplay=NULL;
                    fromDisplay=NULL;
                    kill(displayPid,SIGTERM);
                    waitpid(displayPid,NULL,0);
                    displayPid=-1;
                    textDisplay=1;
                    printf("Using ASCII display.\n");
                }
            }
        }
    } else {
        printf("Using ASCII display.\n");
    }
    
    fflush(stdout);
    
    if(whiteEngine||blackEngine) {
        engineComms(0,currentBoard,NULL,0,NULL);
    }
    
    history(currentBoard);
    displayBoard(currentBoard);
    
    int keepRunning=1;
    
    for(int i=0;i<100000&&keepRunning;i++) {
        if(terminateRequested) {
            gracefulShutdown(EXIT_SUCCESS);
        }
        
        if(childExited) {
            int status=0;
            for(int j=0;j<100;j++) {
                if(waitpid(-1,&status,WNOHANG)<=0) {
                    break;
                }
            }
            childExited=0;
        }
        
        if(game_over(currentBoard)!=0) {
            break;
        }
        
        Player currentTurn=player_to_move(currentBoard);
        int engineTurn=validargs(1,&currentTurn,NULL,NULL);
        
        copybd(currentBoard,previousBoard);
        
        if(engineTurn) {
            Move engineMove=0;
            engineComms(1,currentBoard,NULL,0,&engineMove);
            
            if(tournamentMode) {
                printf("@@@");
            }
            
            if(tournamentMode||textDisplay) {
                print_move(currentBoard,engineMove,stdout);
                fputc('\n',stdout);
                fflush(stdout);
            }
            
            recordMove(currentBoard,engineMove);
            boardInteractive(0,NULL,previousBoard,engineMove);
            apply(currentBoard,engineMove);
            displayBoard(currentBoard);
        } else {
            Move humanMove=0;
            
            if(tournamentMode) {
                char inputLine[256];
                
                for(int j=0;j<10000;j++) {
                    if(terminateRequested) {
                        gracefulShutdown(EXIT_SUCCESS);
                    }
                    
                    printf("Your move? ");
                    fflush(stdout);
                    
                    char *check=fgets(inputLine,sizeof(inputLine),stdin);
                    if(check==NULL) {
                        keepRunning=0;
                        break;
                    }
                    
                    if(validargs(2,(void*)inputLine,(void*)currentBoard,(void*)&humanMove)>0) {
                        break;
                    }
                    
                    printf("Eh?\n");
                    fflush(stdout);
                }
                
                if(keepRunning==0) {
                    continue;
                }
                
                print_move(currentBoard,humanMove,stdout);
                fputc('\n',stdout);
                fflush(stdout);
                
                recordMove(currentBoard,humanMove);
                boardInteractive(0,NULL,previousBoard,humanMove);
                
                if(toEngine!=NULL&&enginePid>0) {
                    Player opponent=currentTurn^1;
                    if(validargs(1,&opponent,NULL,NULL)) {
                        engineComms(2,NULL,previousBoard,humanMove,NULL);
                    }
                }
                
                apply(currentBoard,humanMove);
                displayBoard(currentBoard);
            } else {
                if(!textDisplay&&toDisplay!=NULL&&fromDisplay!=NULL) {
                    humanMove=boardInteractive(1,currentBoard,NULL,0);
                    
                    if(humanMove==0) {
                        keepRunning=0;
                        continue;
                    }
                    
                    recordMove(currentBoard,humanMove);
                } else {
                    humanMove=read_move_interactive(currentBoard);
                    
                    if(humanMove==0) {
                        keepRunning=0;
                        continue;
                    }
                    
                    recordMove(currentBoard,humanMove);
                    boardInteractive(0,NULL,previousBoard,humanMove);
                }
                
                if(toEngine!=NULL&&enginePid>0) {
                    Player opponent=currentTurn^1;
                    if(validargs(1,&opponent,NULL,NULL)) {
                        engineComms(2,NULL,previousBoard,humanMove,NULL);
                    }
                }
                
                apply(currentBoard,humanMove);
                displayBoard(currentBoard);
            }
        }
    }
    
    if(terminateRequested) {
        gracefulShutdown(EXIT_SUCCESS);
    }
    
    Player nextPlayer=player_to_move(currentBoard);
    
    if(nextPlayer==X) {
        printf("The game is over...Black has won\n");
    } else {
        printf("The game is over...White has won\n");
    }
    
    printf("(CTRL-C to exit)\n");
    fflush(stdout);
    
    for(int i=0;i<1000000;i++) {
        if(terminateRequested) {
            gracefulShutdown(EXIT_SUCCESS);
        }
        
        if(childExited) {
            int status=0;
            for(int j=0;j<100;j++) {
                if(waitpid(-1,&status,WNOHANG)<=0) {
                    break;
                }
            }
            gracefulShutdown(EXIT_SUCCESS);
        }
        
        pause();
    }
    
    gracefulShutdown(EXIT_SUCCESS);
    return EXIT_SUCCESS;
}

