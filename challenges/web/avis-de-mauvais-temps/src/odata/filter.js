'use strict';

function unquote(raw) {
  // The parser preserves URL-encoded text verbatim in `raw`, so the outer
  // single quotes themselves can arrive as %27. Decode first, then strip the
  // wrapping quotes, then unescape '' → '.
  let decoded;
  try {
    decoded = decodeURIComponent(raw);
  } catch {
    decoded = raw;
  }
  if (decoded.length >= 2 && decoded[0] === "'" && decoded[decoded.length - 1] === "'") {
    decoded = decoded.slice(1, -1);
  }
  return decoded.replace(/''/g, "'");
}

function evalLiteral(node) {
  const edm = node.value;
  const raw = node.raw;
  if (raw === 'null') return null;
  switch (edm) {
    case 'Edm.String':
      return unquote(raw);
    case 'Edm.Boolean':
      return raw === 'true';
    case 'Edm.SByte':
    case 'Edm.Byte':
    case 'Edm.Int16':
    case 'Edm.Int32':
    case 'Edm.Int64':
      return parseInt(raw, 10);
    case 'Edm.Single':
    case 'Edm.Double':
    case 'Edm.Decimal':
      return parseFloat(raw);
    default:
      return raw;
  }
}

// Walk a (First)MemberExpression-or-PropertyPathExpression chain and produce
// either a property value or, if the chain dives into a navigation collection
// with any()/all(), a boolean lambda result.
function evalMember(node, scope, ctx) {
  let cur = node;
  // FirstMemberExpression can wrap either a single member or [lambdaVar, member]
  if (cur.type === 'FirstMemberExpression') {
    if (Array.isArray(cur.value)) {
      // [ LambdaVariableExpression, MemberExpression ]
      const varNode = cur.value[0];
      const member = cur.value[1];
      const varName = varNode.value.name;
      const bound = scope[varName];
      if (bound === undefined) {
        throw new Error('unbound lambda variable: ' + varName);
      }
      return evalMember(member, { ...scope, _self: bound }, ctx);
    }
    return evalMember(cur.value, scope, ctx);
  }
  if (cur.type === 'MemberExpression') {
    return evalMember(cur.value, scope, ctx);
  }
  if (cur.type === 'PropertyPathExpression') {
    const inner = cur.value;
    // simple case: { type: 'ODataIdentifier', value: { name } }
    if (inner.type === 'ODataIdentifier') {
      const propName = inner.value.name;
      const target = scope._self != null ? scope._self : ctx.row;
      return target[propName];
    }
    // navigation+collection case: { current: ODataIdentifier, next: CollectionPathExpression }
    if (inner.current && inner.next) {
      const navName = inner.current.value.name;
      const collection = ctx.navigate(ctx.row, navName);
      const coll = inner.next;
      if (coll.type === 'CollectionPathExpression' && coll.value) {
        const lambda = coll.value;
        if (lambda.type === 'AnyExpression') {
          if (!collection || collection.length === 0) return false;
          const varName = lambda.value.variable.value.name;
          const pred = lambda.value.predicate.value;
          return collection.some(item =>
            !!evalBool(pred, { ...scope, [varName]: item }, ctx)
          );
        }
        if (lambda.type === 'AllExpression') {
          if (!collection || collection.length === 0) return true;
          const varName = lambda.value.variable.value.name;
          const pred = lambda.value.predicate.value;
          return collection.every(item =>
            !!evalBool(pred, { ...scope, [varName]: item }, ctx)
          );
        }
      }
      throw new Error('unsupported collection-path expression');
    }
    throw new Error('unsupported property path shape');
  }
  if (cur.type === 'ODataIdentifier') {
    const target = scope._self != null ? scope._self : ctx.row;
    return target[cur.value.name];
  }
  throw new Error('unsupported member node: ' + cur.type);
}

function evalArg(node, scope, ctx) {
  if (!node || !node.type) {
    throw new Error('null arg node');
  }
  switch (node.type) {
    case 'Literal':
      return evalLiteral(node);
    case 'FirstMemberExpression':
    case 'MemberExpression':
    case 'PropertyPathExpression':
    case 'ODataIdentifier':
      return evalMember(node, scope, ctx);
    case 'MethodCallExpression':
      return evalMethod(node.value, scope, ctx);
    case 'BoolParenExpression':
    case 'CommonExpression':
    case 'ParenExpression':
      return evalArg(node.value, scope, ctx);
    default:
      return evalBool(node, scope, ctx);
  }
}

function evalMethod(node, scope, ctx) {
  const args = (node.parameters || []).map(a => evalArg(a, scope, ctx));
  switch (node.method) {
    case 'startswith':
      return typeof args[0] === 'string' && typeof args[1] === 'string' && args[0].startsWith(args[1]);
    case 'endswith':
      return typeof args[0] === 'string' && typeof args[1] === 'string' && args[0].endsWith(args[1]);
    case 'contains':
    case 'substringof':
      return typeof args[0] === 'string' && typeof args[1] === 'string' && args[0].includes(args[1]);
    case 'tolower':
      return typeof args[0] === 'string' ? args[0].toLowerCase() : args[0];
    case 'toupper':
      return typeof args[0] === 'string' ? args[0].toUpperCase() : args[0];
    case 'trim':
      return typeof args[0] === 'string' ? args[0].trim() : args[0];
    case 'length':
      return typeof args[0] === 'string' ? args[0].length : 0;
    case 'indexof':
      return typeof args[0] === 'string' && typeof args[1] === 'string' ? args[0].indexOf(args[1]) : -1;
    case 'substring':
      if (typeof args[0] !== 'string') return '';
      return args.length === 3 ? args[0].substring(args[1], args[1] + args[2]) : args[0].substring(args[1]);
    case 'concat':
      return String(args[0] || '') + String(args[1] || '');
    default:
      throw new Error('unsupported method: ' + node.method);
  }
}

function evalBool(node, scope, ctx) {
  if (!node || !node.type) return false;
  switch (node.type) {
    case 'BoolParenExpression':
    case 'CommonExpression':
    case 'ParenExpression':
      return evalBool(node.value, scope, ctx);
    case 'AndExpression':
      return !!evalBool(node.value.left, scope, ctx) && !!evalBool(node.value.right, scope, ctx);
    case 'OrExpression':
      return !!evalBool(node.value.left, scope, ctx) || !!evalBool(node.value.right, scope, ctx);
    case 'NotExpression':
      return !evalBool(node.value, scope, ctx);
    case 'EqualsExpression':
      return evalArg(node.value.left, scope, ctx) === evalArg(node.value.right, scope, ctx);
    case 'NotEqualsExpression':
      return evalArg(node.value.left, scope, ctx) !== evalArg(node.value.right, scope, ctx);
    case 'LesserThanExpression':
      return evalArg(node.value.left, scope, ctx) < evalArg(node.value.right, scope, ctx);
    case 'LesserOrEqualsExpression':
      return evalArg(node.value.left, scope, ctx) <= evalArg(node.value.right, scope, ctx);
    case 'GreaterThanExpression':
      return evalArg(node.value.left, scope, ctx) > evalArg(node.value.right, scope, ctx);
    case 'GreaterOrEqualsExpression':
      return evalArg(node.value.left, scope, ctx) >= evalArg(node.value.right, scope, ctx);
    case 'MethodCallExpression':
      return !!evalMethod(node.value, scope, ctx);
    case 'FirstMemberExpression':
    case 'MemberExpression':
    case 'PropertyPathExpression':
    case 'ODataIdentifier':
      return !!evalMember(node, scope, ctx);
    case 'Literal':
      return !!evalLiteral(node);
    default:
      throw new Error('unsupported boolean node: ' + node.type);
  }
}

function buildPredicate(filterNode, navigate) {
  if (!filterNode || filterNode.type !== 'Filter') {
    throw new Error('expected Filter node');
  }
  const expr = filterNode.value;
  return function predicate(row) {
    return !!evalBool(expr, {}, { row, navigate });
  };
}

module.exports = { buildPredicate };
