This README is for Christopher Fu's CS320 shell.

To compile the program, run "make". This should compile the program.
To run the program, type "./cs320sh". A prompt from the program should appear.
To exit the prompt, type "q()" and hit enter.
To clean the dir, type "make clean".

There are no known serious bugs, however, sometimes the prompt will print 
twice instead of once and sometimes it won't print at all. In both cases the
shell should still accept input even though it does not look like it. 
If background processes print to the command line, they may print on the 
same line as the prompt and push the typing cursor to the next line. 
The shell will still accept input but it may look like it doesn't.

The prompt looks like this:

cs320sh ~.../Directory/You/Are/In>  

The directory will be in yellow.
If you type in a command incorrectly to the shell or the shell cannot run
your program, a red x will appear before the next prompt.

x cs320sh ~.../Directory/You/Are/In>  
