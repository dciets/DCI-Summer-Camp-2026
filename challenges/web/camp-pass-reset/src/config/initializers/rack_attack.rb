Rack::Attack.throttled_responder = lambda do |request|
  match_data = request.env['rack.attack.match_data'].to_json
  [ 429, {
    "Content-Type" => "text/html",
  }, ["<details><summary>Slow down. You have been rate limited by rack-attack.</summary> <pre>#{match_data}</pre></details>\n"]]
end

Rack::Attack.throttle('limit new sessions', limit: 1, period: 60) do |req|
  next unless req.post?
  next unless req.path == '/sessions'

  'global throttle new sessions'
end

UUID_PATTERN = /[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}/

Rack::Attack.throttle('limit sessions update failures', limit: 0, period: 10.minutes) do |req|
  next unless req.patch?
  next unless req.path.match?(/\/sessions\/#{UUID_PATTERN}$/i)
  next unless Rails.cache.read("session_update_fail").present?

  'incorrect answer throttle wait 10 min'
end
