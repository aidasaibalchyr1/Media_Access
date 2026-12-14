INSERT INTO storage_places (name_tag, name_cipher)
VALUES (decode($1,'hex'), decode($2,'hex'))
ON CONFLICT (name_tag) DO UPDATE SET name_tag = excluded.name_tag RETURNING id;
