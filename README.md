# University Simple C Reference Compiler #

This is the reference compiler for the University Simple C (USC) language. Although the source code is distributed under the BSD license, please do not share this repository with students. Instead, it is recommended to share the starter code repostory with students: [https://bitbucket.org/uscc/uscc-projects](https://bitbucket.org/uscc/uscc-projects).

For information on the USC language, please see the **docs** subdirectory. Note that you need the MathType plug-in in order to view the language reference .docx file properly.

On Mac OS X, the easiest way to build is using the Xcode project. However, you can also build from the command line using make.

On Windows, you must build through Cygwin, though for code editing convenience there is also a Visual Studio solution file (that still builds through Cygwin). The setup is a bit more complex, so be sure to read the Windows-Build document in **docs**.

On Linux, you must build from the command line using make.

Generally, the directory layout for uscc must be as follows:

```
#!python

(base directory)
   lib (symbolic link to llvm/Debug+Asserts/lib)
   bin (symbolic link to llvm/Debug+Asserts/bin)
   llvm
   uscc
```

Note that the symbolic link to bin is not required to build uscc. However, the testEmit.py unit tests do require that symbolic link because they utilize lli for testing the emitted bitcode.