#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/resource.h>
#include <string.h>
#include <sys/wait.h>

void limit_fork(rlim_t max_procs) {
	struct rlimit rl;
	if (getrlimit(RLIMIT_NPROC, &rl)) {
		perror("getrlimit");
		exit(-1);
	}
	rl.rlim_cur = max_procs;
	if (setrlimit(RLIMIT_NPROC, &rl)) {
		perror("setrlimit");
		exit(-1);
	}
}

int main(int argc, char *argv[]) {

	if (argc != 3) {
		printf("This Program Takes In Two Command Line Arguments: filename, number of processes\n");
		exit(1);
	}
	
	//Makes sure that the first argument is downloads.txt
	if (strcmp(argv[1], "downloads.txt") != 0) {
		printf("First Argument Must Be: downloads.txt\n");
		exit(1);
	}
	
	char *s = argv[2];
	char *endptr;
	long num_proc;

	num_proc = strtol(s, &endptr, 10);
	
	if (*endptr != '\0' || num_proc < 1) {
		printf("Please Enter a Number Greater Than 0\n");
		exit(1);
	}

	//Limits the number of processes depending on second argument plus extra space.
	int max_proc = num_proc + 50;
	limit_fork(max_proc);

	FILE *fp = fopen(argv[1], "r");

	if (fp == NULL) {
		printf("Failed to Open File\n");
		exit(1);
	}
	
	char *buffer = NULL;
	size_t buffer_size = 0;
	int line_count = 0;
	int child_running = 0;
	while (getline(&buffer, &buffer_size, fp) != -1) {
		//Tracks which line is being downloaded during a process
		line_count++;

		//Removes newline for each line
		char *new_line = strchr(buffer, '\n');
		if (new_line != NULL) {
			*new_line = '\0';
		}
		
		//Finds the first space between output file name and url
		char *space = strchr(buffer, ' ');

		*space = '\0';
		char *output_name = buffer;
		char *url = space + 1;
		//Finds the second appearance of a space.	
		space = strchr(url, ' ');
		char *seconds = NULL;
		
		//Checks if max seconds option was provided in each lines
		if (space != NULL) {
			*space = '\0';
			seconds = space + 1;
		}

		//Checks if download request is more than num_proc
		while (child_running >= num_proc) {
			if (wait(NULL) > 0) {
				child_running--;
			}
			else {
				break;
			}
		}

		pid_t child = fork();
		if (child < 0) {
			perror("Failed to fork\n");
			exit(0);
		}

		else if (child == 0) {
			//Triggers if seconds was provided in the line
			if (seconds != NULL) {
				execl("/bin/curl", "curl", "-m", seconds, "-o", output_name, "-s", url, NULL);
			}
			//Triggers if second was not given
			else {
				execl("/bin/curl", "curl", "-o", output_name, "-s", url, NULL);
			}
			perror("execl");
			exit(1);
		}

		child_running++;
		printf("process %d processing line #%d\n", child, line_count);

	}

	//Reaps all children
	while (wait(NULL) > 0) {
		// o7 
	}

	free(buffer);
	fclose(fp);
}
