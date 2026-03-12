Requirements:

1. At moments when the program is waiting for the next user command, there must be no zombie processes. This requirement also applies to background processes. This can be checked by suspending the program execution (Ctrl + Z) and running the ps command to display the process table.

2. exec calls must be made using the forms with the suffix p.

3. For simplicity, it can be assumed that the control symbols |, <, >, >>, & are separated by spaces on both sides. Command arguments cannot contain spaces. For pipelines, the input file can be specified only for the first process, and the output file only for the last process. Error handling is not required.
