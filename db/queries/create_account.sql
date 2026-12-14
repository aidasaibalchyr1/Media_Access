INSERT INTO accounts (id, login_tag, salt, verifier, payload)
SELECT (COALESCE(MAX(id), 0) + 1)::smallint, decode($1, 'hex'), decode($2, 'hex'), decode($3, 'hex'), decode($4, 'hex')
FROM accounts
HAVING NOT $5::boolean OR COUNT(*) = 0
ON CONFLICT DO NOTHING
RETURNING id;
