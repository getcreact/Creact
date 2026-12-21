import babelTraverse from "@babel/traverse";

const traverse: typeof babelTraverse = (babelTraverse as unknown as {default?: typeof babelTraverse}).default ?? babelTraverse;

export default traverse;
