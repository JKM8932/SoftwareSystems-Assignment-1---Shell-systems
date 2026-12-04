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

    ///Stores the index referring to which batch is a & process
    int background_index[MAX_LINE];

    while (1) {

        read_command_line(line, lwd);

        // Batch
        if (command_with_batch(line)){
            parse_batch_or_background(line, batches, background_index, &batchnum);
            launch_program_batch(batches, background_index, batchnum, lwd);
        }
        else{
            not_batch(line, lwd, 0);
        }
    }

    return 0;
}
