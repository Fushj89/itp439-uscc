# -*- coding: utf-8 -*-
#---------------------------------------------------------
# Copyright (c) 2014-2022, Sanjay Madhav
# All rights reserved.
#
# This file is distributed under the BSD license.
# See LICENSE.TXT for details.
#---------------------------------------------------------
import subprocess
import os
import sys
import platform

import unittest
uscc = "../build/uscc/uscc"
gcc = "clang"

__unittest = True

from unittest.runner import TextTestResult

def writeFileToMarkdown(markdownFile, fileNameToWrite):
	markdownFile.write('\n## Output for ' + fileNameToWrite + '\n\n')
	if os.path.isfile(fileNameToWrite + '.txt'):
		with open(fileNameToWrite + '.txt', 'r') as file:
			fileText = file.read()
			markdownFile.write('<pre>')
			markdownFile.write(fileText)
			markdownFile.write('</pre>\n')
	else:
		markdownFile.write('🚨 There was no output!! 🚨\n')

class MarkdownTestResult(TextTestResult):
	def __init__(self, *args, **kwargs):
		super(MarkdownTestResult, self).__init__(*args, **kwargs)
		self.successes = []
		self.markdownText = ''
	
	def addSuccess(self, test):
		super(MarkdownTestResult, self).addSuccess(test)
		self.markdownText += '<tr><td>✅ PASS</td><td>' + self.getTestStr(test) + '</td><td></td></tr>\n'

	def addFailure(self, test, err):
		super(MarkdownTestResult, self).addFailure(test, err)
		self.markdownText += '<tr><td>❌ FAIL</td><td>' + self.getTestStr(test) + '</td>\n'
		self.markdownText += '<td><details closed><summary>Failure Info</summary>\n'
		errMsg = str(err[1])
		errMsg = errMsg[errMsg.find('\n') + 1:]
		errMsg = errMsg.replace('\n\n', '\n')
		self.markdownText += '<pre>' + errMsg + '</pre>' + '</details></td></tr>\n'
	
	def addError(self, test, err):
		super(MarkdownTestResult, self).addError(test, err)
		self.markdownText += '<tr><td>❌ FAIL</td><td>' + self.getTestStr(test) + '</td>\n'
		self.markdownText += '<td><details closed><summary>Failure Info</summary>\n'
		errMsg = str(err[1])
		errMsg = errMsg[errMsg.find('\n') + 1:]
		errMsg = errMsg.replace('\n\n', '\n')
		self.markdownText += '<pre>' + errMsg + '</pre>' + '</details></td></tr>\n'
	
	def getTB(self, err):
		return "".join(traceback.format_tb(err))

	def getMarkdown(self):
		return self.markdownText
	
	def getTestStr(self, test):
		temp = str(test)
		splits = temp.split(' ')
		temp = splits[0]
		return temp[5:]

class AsmTests(unittest.TestCase):
	
	def setUp(self):
		if 'GITHUB_ACTIONS' in os.environ:
			self.isGitHubActions = True
		else:
			self.isGitHubActions = False
		self.longMessage = True
		self.maxDiff = None
		self.buffer = False
		if not os.path.isfile(uscc):
			raise Exception("\n\nCan't run without uscc")

	def internalMultiLineEqual(self, expectedStr, resultStr, failInfo):
		if self.isGitHubActions == True:
			self.assertMultiLineEqual(expectedStr, resultStr, msg='\n' + failInfo)
		else:
			self.assertMultiLineEqual(expectedStr, resultStr, msg='\n' + failInfo)
	
	def checkEmit(self, fileName, printOutput = False):
		# read in expected
		expectFile = open("expected/" + fileName + ".output", "r")
		expectedStr = expectFile.read()
		expectFile.close()
		shouldFail = False
		errorMsgs = ''
		resultStr = ''

		# first compile to asm via uscc
		try:
			resultStr = subprocess.check_output([uscc, "-s", fileName + ".usc"], stderr=subprocess.STDOUT).decode("utf8")
		except subprocess.CalledProcessError as e:
			errorMsgs = e.output.decode("utf8")
			shouldFail = True

		if shouldFail:
			failInfo = '\n\n'
			failInfo = failInfo + fileName + '.usc: uscc error while trying to generate assembly'
			failInfo = failInfo + '\n' + errorMsgs
			self.fail(failInfo)
		
		if printOutput:
			print(resultStr)
			if self.isGitHubActions:
				with open(fileName + ".txt", 'w') as file:
					file.write(resultStr)

		# now assemble into machine code (via gcc)
		try:
			if platform.system() == 'Darwin':
				archStr = subprocess.check_output(['arch']).decode("utf8")
				archStr = archStr.strip()
				if archStr == 'arm64':
					sdkPath = subprocess.check_output(['xcrun', '-sdk', 'macosx', '--show-sdk-path'], stderr=subprocess.STDOUT).decode("utf8")
					sdkPath = sdkPath.strip()
					resultStr = subprocess.check_output(['as', '-arch', 'arm64', '-o', fileName + '.o', fileName + '.s'], stderr=subprocess.STDOUT).decode("utf8")
					resultStr = subprocess.check_output(['ld', '-o', fileName + '.out', fileName + '.o', '-lSystem', '-syslibroot', sdkPath, '-arch', 'arm64'], stderr=subprocess.STDOUT).decode("utf8")
				else:
					resultStr = subprocess.check_output(['clang', '-arch', 'x86_64', fileName + ".s", "-o", fileName + ".out"], stderr=subprocess.STDOUT).decode("utf8")
			else:
				resultStr = subprocess.check_output(['clang', '-no-pie', fileName + ".s", "-o", fileName + ".out"], stderr=subprocess.STDOUT).decode("utf8")
		except subprocess.CalledProcessError as e:
			errorMsgs = e.output.decode("utf8")
			shouldFail = True

		if shouldFail:
			failInfo = '\n\n'
			failInfo = failInfo + fileName + '.s: assembler was unable to generate/link machine code from the assembly'
			failInfo = failInfo + '\n' + errorMsgs
			self.fail(failInfo)

		# now try running and compare output
		try:
			resultStr = subprocess.check_output(["./" + fileName + ".out"], stderr=subprocess.STDOUT).decode("utf8")
			self.internalMultiLineEqual(expectedStr, resultStr, fileName + '.out: Executing native code did not produce expected result')
		except subprocess.CalledProcessError as e:
			self.fail("\n\n" + e.output.decode("utf8"))
			
	def test_emit02(self):
		self.checkEmit("emit02")
		
	def test_emit03(self):
		self.checkEmit("emit03")
		
	def test_emit04(self):
		self.checkEmit("emit04")
		
	def test_emit05(self):
		self.checkEmit("emit05")
		
	def test_emit06(self):
		self.checkEmit("emit06")
		
	def test_emit07(self):
		self.checkEmit("emit07")
		
	def test_emit08(self):
		self.checkEmit("emit08")
		
	def test_emit09(self):
		self.checkEmit("emit09")
		
	def test_emit10(self):
		self.checkEmit("emit10")
		
	def test_emit11(self):
		self.checkEmit("emit11")
		
	#def test_Asm_emit12(self):
	#	self.checkEmit("emit12")
		
	def test_quicksort(self):
		self.checkEmit("quicksort", True)
		
	def test_test015(self):
		self.checkEmit("test015")
		
	def test_test016(self):
		self.checkEmit("test016")
		
	def test_opt01(self):
		self.checkEmit("opt01")
		
	def test_opt02(self):
		self.checkEmit("opt02")
		
	def test_opt03(self):
		self.checkEmit("opt03")
		
	def test_opt04(self):
		self.checkEmit("opt04")	
		
	def test_opt05(self):
		self.checkEmit("opt05")
		
	def test_opt06(self):
		self.checkEmit("opt06")
		
	def test_opt07(self):
		self.checkEmit("opt07")

if __name__ == '__main__':
	result = unittest.main(exit=False,testRunner=unittest.runner.TextTestRunner(resultclass=MarkdownTestResult,verbosity=2)).result
	numFailures = len(result.failures) + len(result.errors)
	
	if 'GITHUB_ACTIONS' in os.environ:
		markdownText = '## ' + os.environ['PA_TO_TEST'].upper() + ' Unit Tests\n\n'
		if numFailures == 0:
			markdownText += '## 🔥 <span style="color: green">100%</span> of the test cases passed!! 😀\n\n'
		else:
			markdownText += '## 🚨🚨 <span style="color: red">' + str(numFailures) + '</span> failed out of '
			markdownText += str(result.testsRun) + ' for a pass rate of '
			pct = (result.testsRun - numFailures) / result.testsRun
			pct *= 100.0
			pct = round(pct, 2)
			markdownText += '<span style="color: red">' + str(pct) + '%</span> 😭😭\n\n'

		markdownText += '## Test Breakdown\n\n'
		markdownText += '<table width="100%">\n'
		markdownText += '<col width="10%" /> <col width="10%" /> <col width="80%" />'
		markdownText += '<thead><tr><th>Result</th><th>Test</th><th>Details</th></tr></thead>\n'
		markdownText += result.getMarkdown()
		markdownText += '</table>\n'
		
		with open(os.environ['GITHUB_STEP_SUMMARY'], 'w') as file:
			file.write(markdownText)
			writeFileToMarkdown(file, 'quicksort')
	
	sys.exit(numFailures)
