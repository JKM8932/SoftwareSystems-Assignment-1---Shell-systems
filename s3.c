#include "s3.h"

//// ---------------------------------------------------------
//// Fundamental shell setup functions

// Constructs shell prompt in powershell/terminal
void construct_shell_prompt(char shell_prompt[], char lwd[])
{
    if (lwd != NULL){
        strcpy(shell_prompt, lwd);
        strcat(shell_prompt, " [s3]$");
        }
    else{
        strcpy(shell_prompt, "[s3]$");
    }
}
// Prints a shell prompt and reads input from the user
void read_command_line(char line[], char lwd[])
{
    while (waitpid(-1, NULL, WNOHANG) > 0) {
    
    };
    char shell_prompt[MAX_PROMPT_LEN];
    construct_shell_prompt(shell_prompt, lwd);
    printf("%s", shell_prompt);
    fflush(stdout);                                         // empty buffer. for many self-done tests, this is not needed. computer automated tests though (shell script), this is needed

    if (fgets(line, MAX_LINE, stdin) == NULL)
    {
        perror("fgets failed");
        exit(1);
    }
    line[strlen(line) - 1] = '\0';
}

//// ---------------------------------------------------------
//// Directory-related functions

// Grab current working directory, store it in string storage lwd
void init_lwd(char lwd[])
{
    getcwd(lwd, MAX_PROMPT_LEN - 6);
}
// Checks if "cd" (change directory) is called as a command
int is_cd(char line[])
{
    if (line == NULL) return 0;
    int i = 0;
    while (line[i] == ' ' || line[i] == '\t') i++;
    if (line[i] == 'c' && line[i + 1] == 'd' && (line[i + 2] == ' ' || line[i + 2] == '\t' || line[i + 2] == '\0')){
        return 1;
    }
    return 0;
}
// Specific function call that carries out cd
void run_cd(char *args[], int argsc, char lwd[])
{
    int result = -1;

    if (args[ARG_1] == NULL){
        result = chdir(getenv("HOME"));
    }
    else{
        result = chdir(args[ARG_1]);
    }

    if (result < 0){
        perror("cd failed");
        return;
    }

    if (getcwd(lwd, MAX_PROMPT_LEN - 6) == NULL){
        perror("getcwd for new cd failed");
    }
}

//// ---------------------------------------------------------
//// Parsing functions, used for splitting up command line into segments

// Basic, splits into arguments
void parse_command(char line[], char *args[], int *argsc)
{
    static glob_t glob_buffer;
    static int glob_used = 0;
    // will tokenise if ' ' or '\t' are detected
    char *token = strtok(line, " \t");
    *argsc = 0;

    if (glob_used){
        globfree(&glob_buffer);
        glob_used = 0; 
    }

    while (token != NULL && *argsc < MAX_ARGS - 1)
    {
        if (glob_command(token)){
            
            size_t past_glob_count = glob_used ? glob_buffer.gl_pathc : 0;

            glob(token, GLOB_NOCHECK | (glob_used ? GLOB_APPEND : 0), NULL, &glob_buffer);
            for (size_t i = past_glob_count; i < glob_buffer.gl_pathc && *argsc < MAX_ARGS - 1; i++){
                args[(*argsc)++] = glob_buffer.gl_pathv[i];
            }
            glob_used = 1;                                                              // next time parse is used, it will know glob has been used in the previous parse, so it clears the previous globbed contents
        }
        else{
            args[(*argsc)++] = token;
        }
        token = strtok(NULL, " \t");
    }
    args[*argsc] = NULL; ///args must be null terminated
}

// Pipes, split into pipe requests
void parse_pipes(char line[], char *pipereqs[], int *pipereqc)
{
    int pipe_in_subshell = 0;
    for (int i = 0; line[i] != '\0'; i++){
        if(line[i] == '('){
            pipe_in_subshell++;
        }
        else if(line[i] == ')' && pipe_in_subshell > 0){
            pipe_in_subshell--;
        }
        else if (line[i] == '|' && pipe_in_subshell > 0){
            line[i] = '\x01';                                   // temporary override
        }
    }



    char *command = strtok(line, "|");
    *pipereqc = 0;
    while (command != NULL)
    {
        for (int i = 0; command[i] != '\0'; i++){
            if (command[i] == '\x01'){
                command[i] = '|';
            }
        }
        pipereqs[(*pipereqc)++] = command;
        command = strtok(NULL, "|");
    }

    pipereqs[*pipereqc] = NULL;
}
// Batches, split into individual batches
void parse_batch_or_background(char line[], char *batches[], int background_index[], int *batchnum)
{
    int depth = 0;
    char *copy_line = line;
    *batchnum = 0;

    for (int i = 0; line[i] != '\0'; i++){
        if(line[i] == '('){
            depth++;
        }
        else if(line[i] == ')' && depth > 0){
            depth--;
        }
        else if ((line[i] == ';' || background_ampersand_command(line, i)) && depth == 0){
            // if line[i] != '&', then that specific batch is not a background task
            background_index[*batchnum] = (line[i] == '&');
            line[i] = '\0';
            batches[(*batchnum)++] = copy_line;
            copy_line = &line[i+1];
        }
    }


    // after the last parse (i.e. ... & echo a, or ... ; echo a), there can still be a "batch" left
    // the last parse (i.e. echo a) is definitely not an & (otherwise, it would have been parsed in previous step)
    // so the last batch is not a background task, but is still a batch to parse_args later
    if (*copy_line != '\0' && strspn(copy_line, " \t") != strlen(copy_line)){
        background_index[*batchnum] = 0;
        batches[(*batchnum)++] = copy_line;
    }
}

// Split command line into subshell segment and non-subshell segment (tail_line);
void extract_subshell(char line[], char subshell_line[], char tail_line[]){
    if (line == NULL || subshell_line == NULL || tail_line == NULL) 
        return;

    // if line has a bunch of ' '
    int i = 0;
    while (line[i] == ' ' || line[i] == '\t') 
        i++;

    if (line[i] != '('){
        subshell_line[0] = '\0';
        tail_line[0] = '\0';
        return;
    }
    // it is ok to terminate here, because extract_subshell is either the first part of a command line, or its the first part of a batch anyways (batch checks for subshell first)

    i++;
    int depth = 1;
    int j = 0;
    int fully_closed = 0;
    while (line[i] != '\0'){
        if (line[i] == '('){
            depth++;
            subshell_line[j++] = line[i++];
        }
        else if (line[i] == ')'){
            depth--;
            if (depth == 0){
                fully_closed = 1;
                i++;
                break;
            }
            subshell_line[j++] = line[i++];
        }
        else {
            subshell_line[j++] = line[i++];
        }
    }
    subshell_line[j] = '\0';

    int tail_len = 0;
    if (fully_closed){
        while (line[i] != '\0') tail_line[tail_len++] = line[i++];
    }
    tail_line[tail_len] = '\0';
}

//// ---------------------------------------------------------
//// Checker function calls

// Checks if there is redirection ('<', '>', ">>")
int command_with_redirection(char line[])
{
    if (line == NULL) return 0;
    int depth = 0;
    for (int i = 0; line[i] != '\0'; i++){
        if (line[i] == '('){
            depth++;
        }
        else if (line[i] == ')' && depth > 0){
            depth--;
        }
        else if ((line[i] == '<' || line[i] == '>') && depth == 0){
            return 1;
        }
    }
    return 0;
}
// Checks if there is pipe symbol ('|')
int command_with_pipe(char line[])
{
    if (line == NULL) return 0;

    int depth = 0;
    for (int i = 0; line[i] != '\0'; i++){
        if (line[i] == '('){
            depth++;
        }
        else if (line[i] == ')' && depth > 0){
            depth--;
        }
        else if (line[i] == '|' && depth == 0){
            return 1;
        }
    }
    return 0;
}
// Checks if batching is required (';')
int command_with_batch(char line[])
{
    if (line == NULL) return 0;

    int depth = 0;
    for (int i = 0; line[i] != '\0'; i++){
        if (line[i] == '('){
            depth++;
        }
        else if (line[i] == ')' && depth > 0){
            depth--;
        }
        else if ((line[i] == ';' || background_ampersand_command(line, i)) && depth == 0){
            return 1;
        }
    }
    return 0;
}
// Checks if there is a subshell (and if it is formatted correctly) ('(' ')')
int is_subshell(char line[])                        // check
{
    if (line == NULL) return 0;

    int depthofparam = 0, i = 0;
    while (line[i] == ' ' || line[i] == '\t'){
        i++;
    }
    if (line[i] != '('){
        return 0;                                   // not a subshell
    }

    for (int j = i; line[j] != '\0'; j++){
        if (line[j] == '('){
            depthofparam++;
        }
        else if (line[j] == ')'){
            if (depthofparam == 0){
                return 0;
            }
            depthofparam--;
            if (depthofparam == 0){
                return 1;
            }
        }
    }

    return 0;
}
// Check if glob
int glob_command(char line[]){
    if (line == NULL) return 0;

    int depth = 0;
    for (int i = 0; line[i] != '\0'; i++){
        if (line[i] == '('){
            depth++;
        }
        else if (line[i] == ')' && depth > 0){
            depth--;
        }
        else if ((line[i] == '*' || line[i] == '?') && depth == 0){
            return 1;
        }
    }
    return 0;
}
// Check if a background request 
int background_ampersand_command(char line[], int i)
{
    if (line[i] != '&') return 0;
    // && and &> are not valid background operators
    if (line[i+1] == '&' || line[i+1] == '>') return 0;
    // && and 2>&1 are not valid background operators
    if (i > 0 && (line[i-1] == '&' || line[i-1] == '>')) return 0;
    return 1;
}

//// ---------------------------------------------------------
//// General function

void not_batch(char line[], char lwd[], int background_process){
    //Stores pointers to command arguments.
    ///The first element of the array is the command name.
    char *args[MAX_ARGS];

    ///Stores the number of arguments
    int argsc = 0;

    // cd
    if (is_cd(line)){
        parse_command(line, args, &argsc);
        run_cd(args, argsc, lwd); 
    }

    // Pipe
    else if (command_with_pipe(line)){
        ///Stores the individual pipe processes
        char *pipereqs[MAX_LINE];
        ///Stores the number of individual pipe commands
        int pipereqc = 0;
        parse_pipes(line, pipereqs, &pipereqc);
        launch_program_pipe(pipereqs, pipereqc, background_process);
    }
    
    // by default, subshell is put here as the program gives priority to batch, cd, or pipe first
    // inside of batches, each batch is checked from left to right
    // cd and pipe will be checked, and both will fail if the observed batch is a subshell (and not a subshell that is piped)
    // is_cd checks the first two characters, and command_with_pipe has checks for whether it is nested in a subshell
    else if (is_subshell(line)){
        char subshell_line[MAX_LINE];
        char tail_line[MAX_LINE];
        extract_subshell(line, subshell_line, tail_line);
        launch_subshell(subshell_line, tail_line, background_process);

    }

    // Redirection
    else if (command_with_redirection(line)){
        parse_command(line, args, &argsc);
        launch_program_with_redirection(args, argsc, NULL, NULL, background_process);
    }

    // Basic
    else {
        parse_command(line, args, &argsc);
        launch_program(args, argsc, NULL, NULL, background_process);
    }
}

//// ---------------------------------------------------------
//// Launch related functions

/// Basic
// Basic child function
void child(char *args[], int argsc)
{
    if (argsc == 0) return;                                 // if no argument -> no need to launch program
    execvp(args[ARG_PROGNAME], args);

    fprintf(stderr, "execvp failed\n");
    exit(1);

}
// Basic launch function
pid_t launch_program(char *args[], int argsc, int *FD_PREAD, int *FD_PWRITE, int background_process)
{
    if (argsc == 0) return -1;                                 // if no argument -> no need to launch program
    if (strcmp(args[ARG_PROGNAME], "exit") == 0){
        exit(EXIT_SUCCESS);
    }

    //FD_PREAD or FD_PWRITE -> Pipe
    //background_process -> background
    int wait_child = (FD_PREAD == NULL && FD_PWRITE == NULL && !background_process);

    int rc = fork();
    if (rc < 0)
    {
        fprintf(stderr, "fork failed\n");
        exit(1);
    }

    else if (rc == 0)
    {                                      // child process
        if (FD_PREAD != NULL){
            dup2(*FD_PREAD, STDIN_FILENO);
            close(*FD_PREAD);
        }
        if (FD_PWRITE != NULL){
            dup2(*FD_PWRITE, STDOUT_FILENO);
            close(*FD_PWRITE);
        }
        fprintf(stderr, "(Read Pipe) Child (pid:%d)\n", getpid());
        child(args, argsc);
    }                

    else
    {
        if (FD_PREAD != NULL){
            close(*FD_PREAD);
        }
        if (FD_PWRITE != NULL){
            close(*FD_PWRITE);
        }

        if (wait_child){
            fprintf(stderr, "Parent (pid:%d)\n", getpid());
            waitpid(rc, NULL, 0);
        }
        else if (background_process) {
            fprintf(stderr, "(Read Pipe) (Background) Parent (pid:%d), Skipping...\n", rc);
            fflush(stdout);
        }
        else{
            fprintf(stderr, "(Read Pipe) Parent (pid:%d), Skipping...\n", rc);
        }
        return rc;
    }

    return -1;
}

/// Redirection
// Child function for (output) redirection
void child_with_output_redirected(char *args[], int argsc, char *out_loc)
{
    if (argsc == 0) return;                                                     // if no argument -> no need to launch program
    int fd_write = -1;
    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], ">") == 0 || strcmp(args[i], ">>") == 0) {
            if (strcmp(args[i], ">>") == 0){
                fd_write = open(out_loc, O_WRONLY | O_CREAT | O_APPEND, 0644);  // O_WRONLY allows writing, O_CREAT allows creation, O_APPEND allows appending
                break;
            }
            else{
                fd_write = open(out_loc, O_WRONLY | O_CREAT | O_TRUNC, 0644);   // O_WRONLY allows writing, O_CREAT allows creation, O_TRUNC allows overwrite
                break;
            }
        }
    }

    if (fd_write==-1){
        perror("Unable to open file to write");
        exit(EXIT_FAILURE);
    }
    fprintf(stderr, "File %s linked\n", out_loc);                                // debug

    dup2(fd_write, STDOUT_FILENO);                                              // dup2 -> duplicate fd_write location to replace STDOUT_FILENO (standard input)
    close(fd_write);                                                            // close original fd_write after
}
// Child function for (input) redirection
void child_with_input_redirected(char *args[], int argsc, char *in_loc)
{
    if (argsc == 0) return;                                                     // if no argument -> no need to launch program
    int fd_read = open(in_loc, O_RDONLY);                                       // setup reading from input_file as read-only
    if (fd_read == -1){
        perror("Unable to open file to read");
        exit(EXIT_FAILURE);
    }
    fprintf(stderr, "File %s linked\n", in_loc);                                // debug

    dup2(fd_read, STDIN_FILENO);                                                // dup2 -> duplicate fd_read location to replace STDIN_FILENO (standard input)
    close(fd_read);                                                             // close original fd_read after
}

void child_redir_args_cleanup(char *args[]){
    for (int i = 0; args[i] != NULL; i++){
        if (strcmp(args[i], ">") == 0 || strcmp(args[i], "<") == 0 || strcmp(args[i], ">>") == 0){
            args[i] = NULL;
            break;
        }
    }
}

void child_redirection_handler(char *args[], int argsc, int *FD_PREAD, int *FD_PWRITE, char *in_loc, char *out_loc, int flagin, int flagout){
    if (flagin){
        child_with_input_redirected(args, argsc, in_loc);
        if (FD_PWRITE != NULL){
            dup2(*FD_PWRITE, STDOUT_FILENO);
            close(*FD_PWRITE);
        }
    }
    if (flagout){
        child_with_output_redirected(args, argsc, out_loc);
        if (FD_PREAD != NULL){
            dup2(*FD_PREAD, STDIN_FILENO);
            close(*FD_PREAD);
        }
    }
    child_redir_args_cleanup(args);
}

void locate_redirection_locations(char *args[], char **in_loc, char **out_loc, int *flagin, int *flagout){
    for (int i = 0; args[i] != NULL; i++){
        if (strcmp(args[i], "<") == 0){
            if (args[i + 1] == NULL){
                fprintf(stderr, "missing argument for input redirection!\n");
                return;
            }
            *in_loc = args[i + 1];
            *flagin = 1;
        }
        else if (args[i][0] == '<' && args[i][1] != '\0'){
            *in_loc = args[i] + 1;
            *flagin = 1;
        }

        // args[i] = >, or args[i] = >>
        if (strcmp(args[i], ">") == 0 || strcmp(args[i], ">>") == 0){
            if (args[i + 1] == NULL){
                fprintf(stderr, "missing argument for output redirection!\n");
                return;
            }
            *out_loc = args[i + 1];
            *flagout = 1;
        }
        // args[i] = >>(giberrish) -> it is not a ' ' due to parsing, so it's NULL or an argument. I
        else if (args[i][0] == '>' && args[i][1] == '>'){
            *out_loc = args[i] + 2;                         // position wise, this is the same as args[i][2], however, args[i][2] returns a character only, whereas args[i]+2 would return a string
            *flagout = 1;
        }
        else if (args[i][0] == '>' && args[i][1] != '\0'){
            *out_loc = args[i] + 1;
            *flagout = 1;
        }
    }
}
// Launch function for redirection
pid_t launch_program_with_redirection(char *args[], int argsc, int *FD_PREAD, int *FD_PWRITE, int background_process)
{
    if (argsc == 0) return -1;
    int flagin = 0, flagout = 0;
    char *in_loc = NULL, *out_loc = NULL;
    locate_redirection_locations(args, &in_loc, &out_loc, &flagin, &flagout);
    int rc = fork();
    if (rc < 0){ perror("fork failed"); exit(1); }
    if (rc == 0){
        child_redirection_handler(args, argsc, FD_PREAD, FD_PWRITE, in_loc, out_loc, flagin, flagout);
        execvp(args[ARG_PROGNAME], args);
        fprintf(stderr, "redirection child execvp failed\n");
        exit(1);
    }
    else{
        if (!background_process){
            waitpid(rc, NULL, 0);
        }
        return rc;
    }
    return -1;
}


/// Pipes
void launch_program_pipe(char *pipereqs[], int pipereqc, int background_process)
{
    pid_t pids[MAX_PIPES];
    int prev_FD_PREAD = -1;
    char *args[MAX_ARGS];
    int argsc = 0;
    for (int i = 0; i < pipereqc; i++){
        int redir = command_with_redirection(pipereqs[i]);
        int next_pipe = (i + 1 < pipereqc);
        int fd[2];
        if (next_pipe){
            int rc = pipe(fd);
            if (rc < 0){
                perror("pipe failed");
                exit(EXIT_FAILURE);
            }
        }

        int *FD_PREAD = (i > 0) ? &prev_FD_PREAD : NULL;
        int *FD_PWRITE = next_pipe ? &fd[1] : NULL;
        parse_command(pipereqs[i], args, &argsc);

        if (redir){
            pids[i] = launch_program_with_redirection(args, argsc, FD_PREAD, FD_PWRITE, background_process);
        }
        else{
            pids[i] = launch_program(args, argsc, FD_PREAD, FD_PWRITE, background_process);
        }

        if (i > 0) close(prev_FD_PREAD);
        if (next_pipe) prev_FD_PREAD = fd[0];
    }
    if (!background_process){
        for (int i = 0; i < pipereqc; i++)
            // in case pids[i] = -1
            if (pids[i] > 0){
                waitpid(pids[i], NULL, 0);
            }
    }
}


/// Batch
// launch function for batch command lines
void launch_program_batch(char *batches[], int background_index[], int batchnum, char lwd[])
{
    for (int i = 0; i < batchnum; i++){
        not_batch(batches[i], lwd, background_index[i]);
    }
}

/// Subshell
// this is the subshell fork child function, it's basically like main/launch_program_batch
void child_subshell_handler(char subshell[]){
    char lwd[MAX_PROMPT_LEN-6];
    init_lwd(lwd);

    if (command_with_batch(subshell)){
        char *batches[MAX_LINE];
        int batchnum = 0;
        int background_index[MAX_LINE];
        parse_batch_or_background(subshell, batches, background_index, &batchnum);
        launch_program_batch(batches, background_index, batchnum, lwd);
    }
    else{
        not_batch(subshell, lwd, 0); 
    }
    // exit(0) is needed here as subshell is a forked process
    exit(0);
}

// this is the main "parent" function that creates the fork for a valid subshell
void launch_subshell(char subshell[], char tail_line[], int background_process)
{
    char *tail_args[MAX_ARGS];
    int tail_argsc = 0;
    int flagin = 0, flagout = 0;
    char *in_loc = NULL, *out_loc = NULL;
    tail_args[0] = NULL;

    if (tail_line[0] != '\0'){
        parse_command(tail_line, tail_args, &tail_argsc);
        locate_redirection_locations(tail_args, &in_loc, &out_loc, &flagin, &flagout);
    }

    int rc = fork();
    if (rc < 0){ 
        perror("fork subshell failed"); 
        return; 
    }
    else if (rc == 0){
        if (flagin || flagout){
            child_redirection_handler(tail_args, tail_argsc, NULL, NULL, in_loc, out_loc, flagin, flagout);
        }
        child_subshell_handler(subshell);
        exit(0);
    }
    else{
        if(!background_process){
            waitpid(rc, NULL, 0);
        }
    }
}
   
