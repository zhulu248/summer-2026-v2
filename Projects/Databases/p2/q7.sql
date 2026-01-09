/*

Query 7: Event-Heavy States (12 points)

Public: 6 points • Private: 6 points

Query 7 asks you to identify the states in which the most Fakebook events are held. 
If more than one state is tied for hosting the most Fakebook events, 
all states involved in the tie should be returned, listed in ascending order by state name. 
You also need to report how many events are held in those state(s). 
You can assume that there is at least 1 Fakebook event.

*/

CREATE VIEW counts AS 
SELECT c.state_name, COUNT(*) AS state_event_count
FROM Public_Cities c 
JOIN Public_User_Events e 
ON c.city_id = e.event_city_id 
GROUP BY c.state_name;

SELECT c1.state_name, c1.state_event_count
FROM counts c1
WHERE c1.state_event_count = (SELECT MAX(c2.state_event_count) FROM counts c2)
ORDER BY c1.state_name ASC;

DROP VIEW counts; 