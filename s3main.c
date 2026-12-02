#include "s3.h"
// gcc *.c -o s3

int main(int argc, char *argv[]){

    ///Stores the command line input
    char line[MAX_LINE];

    ///The last (previous) working directory 
    char lwd[MAX_PROMPT_LEN-6]; 

    init_lwd(lwd);///Implement this function: initializes lwd with the cwd (using getcwd)

    ///Stores the individual batch processes
    char *batches[MAX_LINE];

    ///Stores the number of individual batch processes
    int batchnum;

    while (1) {

        read_command_line(line, lwd);

        // Batch
        if (command_with_batch(line)){
            parse_batch(line, batches, &batchnum);
            launch_program_batch(batches, batchnum, lwd);
            reap();
        }
        else{
            not_batch(line, lwd);
        }
    }

    return 0;
}
