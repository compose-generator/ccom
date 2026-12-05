/*
Copyright © 2021-2026 Compose Generator Contributors
All rights reserved.
*/

#include "Analyzer.h"

// -------------------------------------------------- Public functions -------------------------------------------------

Analyzer::Analyzer(bool isSingleStatement, const std::string &fileInput, JSONParser jsonParser,
                   const std::string &inputCommentLineIdentifiers, const std::string &inputCommentBlockOpenIdentifiers,
                   const std::string &inputCommentBlockCloseIdentifiers)
    : jsonParser(std::move(jsonParser)) {
  this->isSingleStatement = isSingleStatement;

  // Initialize parser
  parser = Parser(isSingleStatement, fileInput, inputCommentLineIdentifiers, inputCommentBlockOpenIdentifiers,
                  inputCommentBlockCloseIdentifiers);

  // Parse abstract syntax tree
  ast = parser.parseAST();
}

void Analyzer::executeAnalysis() {
  // Execute checks
  checkDataTypeCompatibility();
  // ToDo: Add more checks here
}

// ------------------------------------------------- Private functions -------------------------------------------------

void Analyzer::checkDataTypeCompatibility() {
  if (isSingleStatement) {
    if (ast->type != ASTRootNode::STMT_LST_EXPR)
      throw std::runtime_error("Input was no single statement list");
    auto *stmtLst = static_cast<ASTStmtListNode *>(ast);
    checkDataTypeCompatibilityStmtList(stmtLst);
  } else {
    auto *content = static_cast<ASTContentExprNode *>(ast);
    checkDataTypeCompatibilityContent(content);
  }
}

void Analyzer::checkDataTypeCompatibilityContent(ASTContentExprNode *content) {
  // Loop through sections
  for (const std::unique_ptr<ASTContentBlockExprNode> &contentBlock : content->contentBlocks) {
    if (contentBlock->type == ASTArbitraryExprNode::SECTION_EXPR) {
      auto *relevantSection = static_cast<ASTSectionExprNode *>(contentBlock.get());
      // Loop through comBlocks
      for (const std::unique_ptr<ASTComBlockExprNode> &comBlock : relevantSection->comBlocks) {
        switch (comBlock->type) {
        case ASTComBlockExprNode::COM_LINE_BLOCK_EXPR: {
          auto *lineBlockExpr = static_cast<ASTComLineBlockExprNode *>(comBlock.get());
          checkDataTypeCompatibilityStmtList(lineBlockExpr->ifBlock->stmtList.get());
          continue;
        }
        case ASTComBlockExprNode::COM_BLOCK_BLOCK_EXPR: {
          auto *blockBlockExpr = static_cast<ASTComBlockBlockExprNode *>(comBlock.get());
          checkDataTypeCompatibilityStmtList(blockBlockExpr->ifBlock->stmtList.get());
          continue;
        }
        default:
          throw std::runtime_error("Got unknown ComBlock object");
        }
      }
    }
  }
}

void Analyzer::checkDataTypeCompatibilityStmtList(ASTStmtListNode *stmtLst) {
  // Loop through statements
  for (const std::unique_ptr<ASTStmtNode> &stmt : stmtLst->stmts) {
    if (stmt->type == ASTCompStmtNode::COMP_STMT_EXPR) {
      auto *compStmt = static_cast<ASTCompStmtNode *>(stmt.get());
      checkDataTypeCompatibilityCompStmt(compStmt);
    } else if (stmt->type == ASTStmtNode::CONTAINS_STMT_EXPR) {
      auto *containsStmt = static_cast<ASTContainsStmtNode *>(stmt.get());
      checkDataTypeCompatibilityContainsStmt(containsStmt);
    }
  }
}

void Analyzer::checkDataTypeCompatibilityCompStmt(ASTCompStmtNode *compStmt) {
  // Abort check successfully when the key does not exist. Non-existent keys will be evaluated to false by the interpreter
  if (!jsonParser.jsonKeyExists(compStmt->key))
    return;
  // Check if 'value' has the same type as the JSON key value
  checkValueType(jsonParser.getJSONValueFromKey(compStmt->key), compStmt->value.get());
}

void Analyzer::checkDataTypeCompatibilityContainsStmt(ASTContainsStmtNode *containsStmt) {
  // Abort check successfully when the list key does not exist. The interpreter evaluates this case
  if (!jsonParser.jsonKeyExists(containsStmt->listKey))
    return;
  json listValue = jsonParser.getJSONValueFromKey(containsStmt->listKey);
  // Check every element of the list (or the object itself) that has the value key
  auto checkElement = [&](const json &element) {
    if (JSONParser::jsonKeyExists(element, containsStmt->valueKey))
      checkValueType(JSONParser::getJSONValueFromKey(element, containsStmt->valueKey), containsStmt->value.get());
  };
  if (listValue.is_array()) {
    for (const json &element : listValue)
      checkElement(element);
  } else if (listValue.is_object()) {
    checkElement(listValue);
  }
}

void Analyzer::checkValueType(const json &jsonKeyValue, ASTValueExprNode *value) {
  switch (value->type) {
  case ASTValueExprNode::STRING_EXPR:
    if (!jsonKeyValue.is_string())
      throw IncompatibleTypesException(jsonKeyValue.dump(), "a string");
    return;
  case ASTValueExprNode::BOOLEAN_EXPR:
    if (!jsonKeyValue.is_boolean())
      throw IncompatibleTypesException(jsonKeyValue.dump(), "a boolean");
    return;
  case ASTValueExprNode::NUMBER_EXPR:
    if (!jsonKeyValue.is_number_integer())
      throw IncompatibleTypesException(jsonKeyValue.dump(), "an integer");
    return;
  case ASTValueExprNode::VALUE_EXPR:
    throw UnknownDataTypeException(jsonKeyValue.dump());
  }
}
