DELETE FROM cards
WHERE number_tag = decode($1,'hex') AND level <= $2 RETURNING id;
