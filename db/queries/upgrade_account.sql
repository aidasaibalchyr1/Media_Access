UPDATE accounts
SET login_tag = decode($1, 'hex'), salt = decode($2, 'hex'), verifier = decode($3, 'hex'), payload = decode($4, 'hex')
WHERE id = $5::smallint AND login_tag IS NULL
RETURNING id;
