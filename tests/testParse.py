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
import traceback

import unittest
uscc = "../build/uscc/uscc"

__unittest = True

from unittest.runner import TextTestResult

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
		self.markdownText += '<td><details closed markdown="block"><summary>Failure Info</summary>\n'
		errMsg = str(err[1])
		errMsg = errMsg[errMsg.find('\n') + 1:]
		print(bytes(errMsg, 'utf8'))
		self.markdownText += '<pre>' + errMsg + '</pre>' + '</details></td></tr>\n'

	def addError(self, test, err):
		super(MarkdownTestResult, self).addError(test, err)
		self.markdownText += '<tr><td>❌ FAIL</td><td>' + self.getTestStr(test) + '</td>\n'
		self.markdownText += '<td><details closed markdown="block"><summary>Failure Info</summary>\n'
		errMsg = str(err[1])
		errMsg = errMsg[errMsg.find('\n') + 1:]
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

class ParseTests(unittest.TestCase):
	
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
		if self.isGitHubActions:
			self.assertMultiLineEqual(expectedStr, resultStr, msg='\n' + failInfo)
		else:
			self.assertMultiLineEqual(expectedStr, resultStr, msg='\n' + failInfo)

	def checkAST(self, fileName):
		# read in expected
		expectFile = open("expected/" + fileName + ".ast", "r")
		expectedStr = expectFile.read()
		expectFile.close()
		shouldFail = False
		errorMsgs = ''
		try:
			resultStr = subprocess.check_output([uscc, "-a", fileName + ".usc"], stderr=subprocess.STDOUT).decode("utf8")
			self.internalMultiLineEqual(expectedStr, resultStr, fileName + ".usc: AST doesn't match")
		except subprocess.CalledProcessError as e:
			errorMsgs = e.output.decode("utf8")
			errorMsgs = errorMsgs.replace('\r\n','\n')
			shouldFail = True
		
		if shouldFail:
			failInfo = '\n\n'
			failInfo = failInfo + fileName + '.usc: did not compile, but it should have'
			failInfo = failInfo + '\n' + errorMsgs
			self.fail(failInfo)
	
	def checkError(self, fileName):
		# read in expected
		expectFile = open("expected/" + fileName + ".err", "r")
		expectedStr = expectFile.read()
		expectFile.close()
		outputStr = ''
		checkOutput = False
		
		try:
			subprocess.check_output([uscc, "-a", fileName + ".usc"], stderr=subprocess.STDOUT)
		except subprocess.CalledProcessError as e:
			outputStr = e.output.decode("utf8")
			outputStr = outputStr.replace('\r\n','\n')
			checkOutput = True
		
		if checkOutput:

			# print("xxxxxxxxxxxxxx outputStr xxxxxxxxxxxxx")
			# print(outputStr)

			# print("xxxxxxxxxxxxxx expectedStr xxxxxxxxxxxxx")
			# print(expectedStr)



			self.internalMultiLineEqual(expectedStr, outputStr, fileName + ".usc: uscc error messages don't match")



		else:
			failInfo = '\n\n'
			failInfo = failInfo + fileName + '.usc: compiled but should not have'
			self.fail(failInfo)
	
	def test_test001(self):
		self.checkAST("test001")
	
	def test_test002(self):
		self.checkAST("test002")

	def test_test003(self):
		self.checkAST("test003")

	def test_test004(self):
		self.checkAST("test004")

	def test_test005(self):
		self.checkAST("test005")
	
	def test_test006(self):
		self.checkAST("test006")
	
	def test_test007(self):
		self.checkAST("test007")
	
	def test_test008(self):
		self.checkAST("test008")
	
	def test_test009(self):
		self.checkAST("test009")
	
	def test_test010(self):
		self.checkAST("test010")
	
	def test_test011(self):
		self.checkAST("test011")
	
	def test_test012(self):
		self.checkAST("test012")
	
	def test_test013(self):
		self.checkAST("test013")
	
	def test_test014(self):
		self.checkAST("test014")

	def test_test015(self):
		self.checkAST("test015")

	def test_test0106(self):
		self.checkAST("test016")

	def test_quicksort(self):
		self.checkAST("quicksort")
	
	def test_parse01e(self):
		self.checkError("parse01e")

	def test_parse02e(self):
		self.checkError("parse02e")
		
	def test_parse03e(self):
		self.checkError("parse03e")
		
	def test_parse04e(self):
		self.checkError("parse04e")

	def test_parse05e(self):
		self.checkError("parse05e")
		
	def test_parse06e(self):
		self.checkError("parse06e")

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
	
	sys.exit(numFailures)
