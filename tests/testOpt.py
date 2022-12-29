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

import unittest
uscc = "../build/uscc/uscc"
lli = "../../llvm-project/build/bin/lli"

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

class EmitTests(unittest.TestCase):
	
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
		global lli
		if not os.path.isfile(lli):
			if not os.path.isfile('/usr/bin/lli-15'):
				raise Exception("\n\nlli not found at ../../bin/lli nor at /usr/bin/lli-15")
			else:
				lli = '/usr/bin/lli-15'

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

		# first compile the .bc using uscc
		try:
			if printOutput:
				resultStr = subprocess.check_output([uscc, "-O", "-p", fileName + ".usc"], stderr=subprocess.STDOUT).decode('utf8')
				print(resultStr)
				if self.isGitHubActions:
					with open(fileName + ".txt", 'w') as file:
						file.write(resultStr)
			else:
				resultStr = subprocess.check_output([uscc, "-O", fileName + ".usc"], stderr=subprocess.STDOUT).decode('utf8')
		except subprocess.CalledProcessError as e:
			errorMsgs = e.output.decode("utf8")
			shouldFail = True

		if shouldFail:
			failInfo = '\n\n'
			failInfo = failInfo + fileName + '.usc: did not compile, but it should have'
			failInfo = failInfo + '\n' + errorMsgs
			self.fail(failInfo)
		
		# now run it in lli and compare the output
		try:
			resultStr = subprocess.check_output([lli, fileName + ".bc"], stderr=subprocess.STDOUT).decode("utf8")
			self.internalMultiLineEqual(expectedStr, resultStr, fileName + '.bc: Bitcode interpretation did not produce expected result')
		except subprocess.CalledProcessError as e:
			errorMsgs = e.output.decode("utf8")
			shouldFail = True

		if shouldFail:
			failInfo = '\n\n'
			failInfo = failInfo + fileName + '.bc: Bitcode caused error in lli'
			failInfo = failInfo + '\n' + errorMsgs
			self.fail(failInfo)
			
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
		
	def test_emit12(self):
		self.checkEmit("emit12")
		
	def test_quicksort(self):
		self.checkEmit("quicksort")
		
	def test_test015(self):
		self.checkEmit("test015")
		
	def test_test016(self):
		self.checkEmit("test016")
		
	def test_opt01(self):
		self.checkEmit("opt01", printOutput = True)
		
	def test_opt02(self):
		self.checkEmit("opt02")
		
	def test_opt03(self):
		self.checkEmit("opt03")
		
	def test_opt04(self):
		self.checkEmit("opt04")	
		
	def test_opt05(self):
		self.checkEmit("opt05", printOutput = True)
		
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
			writeFileToMarkdown(file, 'opt01')
			writeFileToMarkdown(file, 'opt05')
	
	sys.exit(numFailures)
